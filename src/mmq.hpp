// mmq.hpp - funções comuns do Método dos Mínimos Quadrados (MMQ)
// Usado pelos ajustes linearizáveis e também pode ser usado no ajuste quadrático.
#ifndef MMQ_HPP
#define MMQ_HPP

#include <vector>

// Reta de mínimos quadrados:  Y = a0 + a1 * X
struct Reta {
    double a0 = 0;
    double a1 = 0;
    // somatórios que aparecem no sistema normal (vão para a tabela)
    double somaX = 0, somaY = 0, somaX2 = 0, somaXY = 0;
};

// Sistema normal da reta (n = número de pontos):
//   n*a0   + SX*a1  = SY
//   SX*a0  + SX2*a1 = SXY
// Resolvido pela regra de Cramer (é um sistema 2x2).
inline Reta ajustarReta(const std::vector<double>& X, const std::vector<double>& Y) {
    Reta r;
    int n = X.size();

    for (int i = 0; i < n; i++) {
        r.somaX  += X[i];
        r.somaY  += Y[i];
        r.somaX2 += X[i] * X[i];
        r.somaXY += X[i] * Y[i];
    }

    double det = n * r.somaX2 - r.somaX * r.somaX;
    r.a1 = (n * r.somaXY - r.somaX * r.somaY) / det;
    r.a0 = (r.somaY - r.a1 * r.somaX) / n;
    return r;
}

// R² = 1 - SQres / SQtot
//   SQres = soma de (y - yAjustado)^2
//   SQtot = soma de (y - media de y)^2
inline double calcularR2(const std::vector<double>& y, const std::vector<double>& yAjustado) {
    int n = y.size();

    double media = 0;
    for (int i = 0; i < n; i++) media += y[i];
    media /= n;

    double sqRes = 0, sqTot = 0;
    for (int i = 0; i < n; i++) {
        sqRes += (y[i] - yAjustado[i]) * (y[i] - yAjustado[i]);
        sqTot += (y[i] - media) * (y[i] - media);
    }
    return 1.0 - sqRes / sqTot;
}

#endif
