
// Em todos os casos o ajuste vira uma reta  Y = a0 + a1 * X
// O R² principal é calculado na escala Original (y contra y ajustado).
// O R² na escala linearizada (Y contra Y ajustado) sai só como informação.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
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
    double a = 0, b = 0;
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
    getline(arq, linha);  // pula o cabeçalho
    while (getline(arq, linha)) {
        replace(linha.begin(), linha.end(), ',', ' ');
        istringstream ss(linha);
        int ano;
        double t, y;
        if (ss >> ano >> t >> y) {
            d.ano.push_back(ano);
            d.t.push_back(t);
            d.y.push_back(y);
        }
    }
    return d;
}

vector<double> logaritmo(const vector<double>& v) {
    vector<double> r;
    for (double x : v) r.push_back(log(x));
    return r;
}

// calcula os dois R² do ajuste (precisa de aj.yAj e da reta já preenchidos)
void calcularRs(Ajuste& aj, const vector<double>& y) {
    aj.r2 = calcularR2(y, aj.yAj);

    vector<double> YAj;
    for (double x : aj.X) YAj.push_back(aj.reta.a0 + aj.reta.a1 * x);
    aj.r2Lin = calcularR2(aj.Y, YAj);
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

// Grava a tabela de cálculo do ajuste (uma linha por ano + linha SOMA no final)
void salvarTabela(const Ajuste& aj, const Dados& d) {
    int n = d.y.size();

    double ymedia = 0;
    for (double y : d.y) ymedia += y;
    ymedia /= n;

    ofstream arq("resultados/tabela_" + aj.nome + ".csv");
    arq << setprecision(10);
    arq << "ano,t,y,X,Y,X2,XY,y_ajustado,erro2,desvio2\n";

    double somaErro2 = 0, somaDesvio2 = 0;
    for (int i = 0; i < n; i++) {
        double erro2 = (d.y[i] - aj.yAj[i]) * (d.y[i] - aj.yAj[i]);
        double desvio2 = (d.y[i] - ymedia) * (d.y[i] - ymedia);
        somaErro2 += erro2;
        somaDesvio2 += desvio2;

        arq << d.ano[i] << "," << d.t[i] << "," << d.y[i] << ","
            << aj.X[i] << "," << aj.Y[i] << ","
            << aj.X[i] * aj.X[i] << "," << aj.X[i] * aj.Y[i] << ","
            << aj.yAj[i] << "," << erro2 << "," << desvio2 << "\n";
    }

    arq << "SOMA,,,"
        << aj.reta.somaX << "," << aj.reta.somaY << ","
        << aj.reta.somaX2 << "," << aj.reta.somaXY << ",,"
        << somaErro2 << "," << somaDesvio2 << "\n";
}

int main() {
    Dados d = lerDados("data/co2_anual.csv");
    cout << d.y.size() << " anos lidos (" << d.ano.front() << " a " << d.ano.back() << ")\n\n";

    vector<Ajuste> ajustes;
    ajustes.push_back(ajusteLinear(d));
    ajustes.push_back(ajusteExponencial(d));
    ajustes.push_back(ajusteLogaritmico(d));
    ajustes.push_back(ajustePotencia(d));

    filesystem::create_directories("resultados");
    ofstream resumo("resultados/resumo_linearizaveis.csv");
    resumo << setprecision(10);
    resumo << "modelo,formula,a,b,R2_original,R2_linearizado\n";

    cout << left << setw(13) << "modelo" << setw(18) << "formula"
         << setw(14) << "a" << setw(14) << "b" << setw(12) << "R2 orig." << "R2 linear.\n";

    for (const Ajuste& aj : ajustes) {
        salvarTabela(aj, d);
        resumo << aj.nome << "," << aj.formula << "," << aj.a << "," << aj.b << ","
               << aj.r2 << "," << aj.r2Lin << "\n";

        cout << left << setw(13) << aj.nome << setw(18) << aj.formula
             << setw(14) << setprecision(7) << aj.a << setw(14) << aj.b
             << setw(12) << setprecision(6) << aj.r2 << aj.r2Lin << "\n";
    }

    cout << "\nTabelas e resumo gravados em resultados/\n";
    return 0;
}
