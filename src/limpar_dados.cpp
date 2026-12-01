#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

using namespace std;

const string ARQ_ENTRADA = "data/raw/co2_mm_mlo.txt";
const string ARQ_SAIDA = "data/co2_anual.csv";
const int MIN_MESES = 12;

struct SomaAno {
    double soma = 0;
    int meses = 0;
    array<bool, 12> encontrados{};
};

int main() {
    ifstream arq(ARQ_ENTRADA);
    if (!arq) {
        cerr << "Não encontrei " << ARQ_ENTRADA << "\nRode antes: make baixar\n";
        return 1;
    }

    map<int, SomaAno> anos;
    int mesesFaltando = 0, numeroLinha = 0;
    string linha;
    while (getline(arq, linha)) {
        numeroLinha++;
        const auto inicio = linha.find_first_not_of(" \t\r");
        if (inicio == string::npos || linha[inicio] == '#') continue;

        istringstream ss(linha);
        int ano, mes;
        double dataDecimal, media;
        if (!(ss >> ano >> mes >> dataDecimal >> media) || ano <= 0 ||
            mes < 1 || mes > 12 || !isfinite(dataDecimal) || !isfinite(media) || media == 0) {
            cerr << "Dados inválidos na linha " << numeroLinha << " de " << ARQ_ENTRADA << "\n";
            return 1;
        }
        SomaAno& s = anos[ano];
        if (s.encontrados[mes - 1]) {
            cerr << "Mês repetido na linha " << numeroLinha << ": " << ano << "/" << mes << "\n";
            return 1;
        }
        s.encontrados[mes - 1] = true;
        if (media < 0) {
            mesesFaltando++;
            continue;
        }
        s.soma += media;
        if (!isfinite(s.soma)) {
            cerr << "Somatório inválido para o ano " << ano << "\n";
            return 1;
        }
        s.meses++;
    }
    if (arq.bad()) {
        cerr << "Falha ao ler " << ARQ_ENTRADA << "\n";
        return 1;
    }

    int primeiroAno = -1, anosMantidos = 0;
    for (const auto& par : anos) {
        if (par.second.meses == MIN_MESES) {
            if (primeiroAno == -1) primeiroAno = par.first;
            anosMantidos++;
        }
    }
    if (anosMantidos == 0) {
        cerr << "Nenhum ano com 12 médias mensais válidas em " << ARQ_ENTRADA << "\n";
        return 1;
    }

    ofstream saida(ARQ_SAIDA);
    if (!saida) {
        cerr << "Não foi possível abrir " << ARQ_SAIDA << " para escrita\n";
        return 1;
    }
    saida << setprecision(8) << "ano,t,co2_ppm\n";
    cout << "Anos descartados (menos de " << MIN_MESES << " meses válidos):\n";
    for (const auto& par : anos) {
        int ano = par.first;
        const SomaAno& s = par.second;
        if (s.meses < MIN_MESES) {
            cout << "  " << ano << " -> " << s.meses << " meses válidos\n";
            continue;
        }
        int t = ano - primeiroAno + 1;
        saida << ano << "," << t << "," << s.soma / s.meses << "\n";
    }
    saida.close();
    if (!saida) {
        cerr << "Falha ao escrever " << ARQ_SAIDA << "\n";
        return 1;
    }
    cout << "\nMeses sem medida no arquivo: " << mesesFaltando << "\n";
    cout << "Anos mantidos: " << anosMantidos << " (primeiro ano = " << primeiroAno << ")\n";
    cout << "Tabela gerada em " << ARQ_SAIDA << "\n";
    return 0;
}
