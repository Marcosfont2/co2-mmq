
// Passos:
//   1. ignora as linhas de comentário (começam com '#')
//   2. ignora meses sem medida (valor negativo, ex.: -99.99)
//   3. calcula a média anual de CO2
//   4. descartei anos incompletos (menos de MIN_MESES meses válidos)
//   5. cria a coluna t = ano - primeiro ano + 1  (t = 1, 2, 3, ...)

#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

using namespace std;

const string ARQ_ENTRADA = "data/raw/co2_mm_mlo.txt";
const string ARQ_SAIDA = "data/co2_anual.csv";
const int MIN_MESES = 12;  // só aceita ano com os 12 meses medidos

struct SomaAno {
    double soma = 0;
    int meses = 0;
};

int main() {
    ifstream arq(ARQ_ENTRADA);
    if (!arq) {
        cerr << "Não encontrei " << ARQ_ENTRADA << "\n";
        cerr << "Rode antes: make baixar\n";
        return 1;
    }

    map<int, SomaAno> anos;  // ano -> soma e quantidade de meses válidos
    int mesesFaltando = 0;
    string linha;

    while (getline(arq, linha)) {
        if (linha.empty() || linha[0] == '#') continue;

        // colunas: ano  mes  data_decimal  media_mensal  ...
        istringstream ss(linha);
        int ano, mes;
        double dataDecimal, media;
        if (!(ss >> ano >> mes >> dataDecimal >> media)) continue;

        anos[ano];  // garante que o ano existe, mesmo se todos os meses faltarem

        if (media < 0) {  // valor negativo = mês sem medida
            mesesFaltando++;
            continue;
        }
        anos[ano].soma += media;
        anos[ano].meses++;
    }

    ofstream saida(ARQ_SAIDA);
    saida << setprecision(8);
    saida << "ano,t,co2_ppm\n";

    int primeiroAno = -1;
    int anosMantidos = 0;

    cout << "Anos descartados (menos de " << MIN_MESES << " meses válidos):\n";
    for (const auto& par : anos) {
        int ano = par.first;
        const SomaAno& s = par.second;

        if (s.meses < MIN_MESES) {
            cout << "  " << ano << " -> " << s.meses << " meses válidos\n";
            continue;
        }
        if (primeiroAno == -1) primeiroAno = ano;

        int t = ano - primeiroAno + 1;
        double media = s.soma / s.meses;
        saida << ano << "," << t << "," << media << "\n";
        anosMantidos++;
    }

    cout << "\nMeses sem medida no arquivo: " << mesesFaltando << "\n";
    cout << "Anos mantidos: " << anosMantidos << " (primeiro ano = " << primeiroAno << ")\n";
    cout << "Tabela gerada em " << ARQ_SAIDA << "\n";
    return anosMantidos > 0 ? 0 : 1;
}
