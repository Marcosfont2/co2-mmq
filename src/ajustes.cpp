#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "mmq.hpp"

using namespace std;

struct Dados {
    vector<int> ano;
    vector<double> t;
    vector<double> y;  // CO2 em ppm
};

struct Ajuste {
    string nome;
    string formula;
    double a = 0, b = 0, c = 0;
    bool quadratico = false;
    double r2Aula = 0;
    vector<double> X, Y;  // valores usados na reta (já transformados)
    Reta reta;
    vector<double> yAj;   // y ajustado, na escala original
    double r2 = 0;        // R² na escala original
    double r2Lin = 0;     // R² na escala linearizada
};

Dados lerDados(const string& caminho) {
    Dados d;
    ifstream arq(caminho);
    if (!arq) {
        cerr << "Não encontrei " << caminho << "\nRode antes: make dados\n";
        exit(1);
    }

    string linha;
    getline(arq, linha);
    if (!linha.empty() && linha.back() == '\r') linha.pop_back();
    if (linha != "ano,t,co2_ppm") throw runtime_error("Cabeçalho inválido em " + caminho);
    while (getline(arq, linha)) {
        if (count(linha.begin(), linha.end(), ',') != 2)
            throw runtime_error("São esperadas três colunas no CSV: " + linha);
        replace(linha.begin(), linha.end(), ',', ' ');
        istringstream ss(linha);
        int ano;
        double t, y;
        string extra;
        if (!(ss >> ano >> t >> y) || (ss >> extra) || ano <= 0 || !isfinite(t) || !isfinite(y) || t <= 0 || y <= 0)
            throw runtime_error("Linha inválida em " + caminho + ": " + linha);
        if (!d.ano.empty() && (ano <= d.ano.back() || t <= d.t.back()))
            throw runtime_error("Anos e tempos devem ser crescentes e distintos.");
        if (t != ano - (d.ano.empty() ? ano : d.ano.front()) + 1)
            throw runtime_error("A coluna t deve ser ano - primeiro ano + 1.");
        d.ano.push_back(ano);
        d.t.push_back(t);
        d.y.push_back(y);
    }
    if (arq.bad()) throw runtime_error("Falha ao ler " + caminho);
    if (d.y.size() < 3) throw runtime_error("São necessários pelo menos três anos para os seis ajustes.");
    return d;
}

vector<double> logaritmo(const vector<double>& v) {
    vector<double> r;
    for (double x : v) {
        if (!isfinite(x) || x <= 0) throw runtime_error("Logaritmo exige valores positivos e finitos.");
        r.push_back(log(x));
    }
    return r;
}

// calcula os dois R² do ajuste (precisa de aj.yAj e da reta já preenchidos)
void calcularRs(Ajuste& aj, const vector<double>& y) {
    aj.r2 = calcularR2(y, aj.yAj);

    vector<double> YAj;
    for (double x : aj.X) YAj.push_back(aj.reta.a0 + aj.reta.a1 * x);
    aj.r2Lin = calcularR2(aj.Y, YAj);
    double media = 0, sqReg = 0, sqTot = 0;
    for (double y : aj.Y) media += y / aj.Y.size();
    for (size_t i = 0; i < aj.Y.size(); ++i) {
        sqReg += pow(YAj[i] - media, 2);
        sqTot += pow(aj.Y[i] - media, 2);
    }
    aj.r2Aula = sqReg / sqTot;
}

Ajuste ajusteLinear(const Dados& d) {
    Ajuste aj;
    aj.nome = "linear";
    aj.formula = "y = a + b*x";
    aj.X = d.t;
    aj.Y = d.y;
    aj.reta = ajustarReta(aj.X, aj.Y);
    aj.a = aj.reta.a0;
    aj.b = aj.reta.a1;
    for (double t : d.t) aj.yAj.push_back(aj.a + aj.b * t);
    calcularRs(aj, d.y);
    return aj;
}

Ajuste ajusteExponencial(const Dados& d) {
    Ajuste aj;
    aj.nome = "exponencial";
    aj.formula = "y = a*e^(b*x)";
    aj.X = d.t;
    aj.Y = logaritmo(d.y);
    aj.reta = ajustarReta(aj.X, aj.Y);
    aj.a = exp(aj.reta.a0);
    aj.b = aj.reta.a1;
    for (double t : d.t) aj.yAj.push_back(aj.a * exp(aj.b * t));
    calcularRs(aj, d.y);
    return aj;
}

Ajuste ajusteLogaritmico(const Dados& d) {
    Ajuste aj;
    aj.nome = "logaritmico";
    aj.formula = "y = a + b*ln(x)";
    aj.X = logaritmo(d.t);
    aj.Y = d.y;
    aj.reta = ajustarReta(aj.X, aj.Y);
    aj.a = aj.reta.a0;
    aj.b = aj.reta.a1;
    for (double t : d.t) aj.yAj.push_back(aj.a + aj.b * log(t));
    calcularRs(aj, d.y);
    return aj;
}

Ajuste ajustePotencia(const Dados& d) {
    Ajuste aj;
    aj.nome = "potencia";
    aj.formula = "y = a*x^b";
    aj.X = logaritmo(d.t);
    aj.Y = logaritmo(d.y);
    aj.reta = ajustarReta(aj.X, aj.Y);
    aj.a = exp(aj.reta.a0);
    aj.b = aj.reta.a1;
    for (double t : d.t) aj.yAj.push_back(aj.a * pow(t, aj.b));
    calcularRs(aj, d.y);
    return aj;
}

Ajuste ajusteGeometrico(const Dados& d) {
    Ajuste aj = ajusteExponencial(d);
    aj.nome = "geometrico";
    aj.formula = "y = b*a^x";
    aj.a = exp(aj.reta.a1);
    aj.b = exp(aj.reta.a0);
    aj.yAj.clear();
    for (double t : d.t) aj.yAj.push_back(aj.b * pow(aj.a, t));
    calcularRs(aj, d.y);
    return aj;
}

Ajuste ajusteQuadratico(const Dados& d) {
    Ajuste aj;
    aj.nome = "quadratico";
    aj.formula = "y = a + b*x + c*x^2";
    aj.quadratico = true;
    aj.X = d.t;
    aj.Y = d.y;
    vector<vector<double>> matriz(3, vector<double>(3, 0));
    vector<double> termos(3, 0);
    for (size_t i = 0; i < d.t.size(); ++i) {
        double potencias[] = {1, d.t[i], d.t[i]*d.t[i]};
        for (int j = 0; j < 3; ++j) {
            termos[j] += potencias[j] * d.y[i];
            for (int k = 0; k < 3; ++k) matriz[j][k] += potencias[j]*potencias[k];
        }
    }
    auto coef = resolverGauss(matriz, termos);
    aj.a = coef[0]; aj.b = coef[1]; aj.c = coef[2];
    for (double t : d.t) aj.yAj.push_back(aj.a + aj.b*t + aj.c*t*t);
    aj.r2 = calcularR2(d.y, aj.yAj);
    double media = 0, reg = 0, total = 0;
    for (double y : d.y) media += y / d.y.size();
    for (size_t i = 0; i < d.y.size(); ++i) {
        reg += pow(aj.yAj[i] - media, 2);
        total += pow(d.y[i] - media, 2);
    }
    aj.r2Aula = reg / total;
    return aj;
}

void fecharArquivo(ofstream& arq) {
    arq.close();
    if (!arq) throw runtime_error("Falha ao gravar arquivo de saída.");
}

// Grava a tabela de cálculo do ajuste (uma linha por ano + linha SOMA no final)
void salvarTabela(const Ajuste& aj, const Dados& d) {
    int n = d.y.size();

    double ymedia = 0;
    for (double y : d.y) ymedia += y;
    ymedia /= n;

    ofstream arq("resultados/tabela_" + aj.nome + ".csv");
    arq << setprecision(17);
    arq << "ano,t,y,X,Y,X2,XY,y_ajustado,erro2,desvio2,Y_ajustado,SQReg_aula,SQTot_aula";
    if (aj.quadratico) arq << ",t2,t3,t4,ty,t2y";
    arq << "\n";
    double mediaY = 0;
    for (double y : aj.Y) mediaY += y / n;
    vector<double> somas(aj.quadratico ? 17 : 12, 0);
    for (int i = 0; i < n; ++i) {
        double t = d.t[i];
        double Yaj = aj.quadratico ? aj.yAj[i] : aj.reta.a0 + aj.reta.a1*aj.X[i];
        vector<double> valores = {t, d.y[i], aj.X[i], aj.Y[i], aj.X[i]*aj.X[i],
            aj.X[i]*aj.Y[i], aj.yAj[i], pow(d.y[i]-aj.yAj[i], 2), pow(d.y[i]-ymedia, 2),
            Yaj, pow(Yaj-mediaY, 2), pow(aj.Y[i]-mediaY, 2)};
        if (aj.quadratico) valores.insert(valores.end(), {t*t, t*t*t, t*t*t*t, t*d.y[i], t*t*d.y[i]});
        arq << d.ano[i];
        for (size_t j = 0; j < valores.size(); ++j) {
            if (!isfinite(valores[j])) throw runtime_error("Valor não finito na tabela.");
            arq << ',' << valores[j];
            somas[j] += valores[j];
        }
        arq << "\n";
    }
    arq << "SOMA";
    for (size_t j = 0; j < somas.size(); ++j) {
        arq << ',';
        if (j != 0 && j != 1 && j != 6 && j != 9) arq << somas[j];
    }
    arq << "\n";
    fecharArquivo(arq);
}

double prever(const Ajuste& aj, double t) {
    double y = 0;
    if (aj.nome == "linear") y = aj.a + aj.b*t;
    else if (aj.nome == "exponencial") y = aj.a * exp(aj.b*t);
    else if (aj.nome == "logaritmico") y = aj.a + aj.b*log(t);
    else if (aj.nome == "potencia") y = aj.a * pow(t, aj.b);
    else if (aj.nome == "geometrico") y = aj.b * pow(aj.a, t);
    else y = aj.a + aj.b*t + aj.c*t*t;
    if (!isfinite(y)) throw runtime_error("Previsão não representável em double.");
    return y;
}

int main(int argc, char** argv) {
    try {
        int anos = 10;
        if (argc > 2) throw runtime_error("Uso: ./bin/ajustes [quantidade_de_anos]");
        if (argc == 2) {
            string valor = argv[1];
            if (valor.empty() || valor.find_first_not_of("0123456789") != string::npos)
                throw runtime_error("A quantidade de anos deve ser um inteiro positivo.");
            anos = stoi(valor);
            if (anos <= 0) throw runtime_error("A quantidade de anos deve ser positiva.");
        }
        Dados d = lerDados("data/co2_anual.csv");
        if (anos > numeric_limits<int>::max() - d.ano.back())
            throw runtime_error("Ano futuro fora do intervalo permitido.");
        vector<Ajuste> ajustes = {ajusteLinear(d), ajusteExponencial(d), ajusteLogaritmico(d),
            ajustePotencia(d), ajusteGeometrico(d), ajusteQuadratico(d)};
        filesystem::create_directories("resultados");
        ofstream resumo("resultados/resumo_ajustes.csv");
        ofstream antigo("resultados/resumo_linearizaveis.csv");
        ofstream previsoes("resultados/previsoes.csv");
        resumo << setprecision(17) << "modelo,formula,a,b,c,R2_original,R2_aula\n";
        antigo << setprecision(17) << "modelo,formula,a,b,R2_original,R2_linearizado\n";
        previsoes << setprecision(17) << "modelo,ano,t,y_previsto\n";
        for (const Ajuste& aj : ajustes) {
            salvarTabela(aj, d);
            resumo << aj.nome << ',' << aj.formula << ',' << aj.a << ',' << aj.b << ',';
            if (aj.quadratico) resumo << aj.c;
            resumo << ',' << aj.r2 << ',' << aj.r2Aula << '\n';
            if (!aj.quadratico) antigo << aj.nome << ',' << aj.formula << ',' << aj.a << ','
                << aj.b << ',' << aj.r2 << ',' << aj.r2Lin << '\n';
            for (int i = 1; i <= anos; ++i) {
                int ano = d.ano.back() + i;
                double t = static_cast<double>(ano) - d.ano.front() + 1;
                previsoes << aj.nome << ',' << ano << ',' << t << ',' << prever(aj, t) << '\n';
            }
            cout << aj.nome << ": R² original = " << setprecision(10) << aj.r2 << '\n';
        }
        fecharArquivo(resumo); fecharArquivo(antigo); fecharArquivo(previsoes);
        cout << d.y.size() << " anos utilizados. Tabelas e " << anos << " anos de previsões em resultados/.\n";
        return 0;
    } catch (const exception& erro) {
        cerr << "Erro: " << erro.what() << '\n';
        return 1;
    }
}
