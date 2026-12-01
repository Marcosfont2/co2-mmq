// mmq.hpp - funções comuns do Método dos Mínimos Quadrados (MMQ)
// Usado pelos ajustes linearizáveis e também pode ser usado no ajuste quadrático.
#ifndef MMQ_HPP
#define MMQ_HPP

#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>

inline void validarVetores(const std::vector<double>& x, const std::vector<double>& y) {
    if (x.empty() || x.size() != y.size())
        throw std::runtime_error("Vetores vazios ou de tamanhos incompatíveis.");
    for (std::size_t i = 0; i < x.size(); ++i)
        if (!std::isfinite(x[i]) || !std::isfinite(y[i]))
            throw std::runtime_error("Valor não finito nos dados ou cálculos.");
}

// Adaptado de Calc_Numerico_uni2/src/gauss.cpp e operations.cpp, com pivoteamento parcial.
inline std::vector<double> resolverGauss(std::vector<std::vector<double>> upper,
                                        std::vector<double> rhs) {
    int n = rhs.size();
    if (n == 0 || upper.size() != rhs.size()) throw std::runtime_error("Sistema inválido.");
    for (const auto& linha : upper) {
        if (linha.size() != rhs.size()) throw std::runtime_error("Matriz não quadrada.");
        validarVetores(linha, rhs);
    }
    for (int k = 0; k < n; ++k) {
        int pivo = k;
        for (int i = k + 1; i < n; ++i)
            if (std::abs(upper[i][k]) > std::abs(upper[pivo][k])) pivo = i;
        std::swap(upper[k], upper[pivo]);
        std::swap(rhs[k], rhs[pivo]);
        double escala = 0;
        for (double valor : upper[k]) escala = std::max(escala, std::abs(valor));
        if (std::abs(upper[k][k]) <= 1e-12 * escala)
            throw std::runtime_error("Sistema singular ou pivô numericamente nulo.");
        for (int i = k + 1; i < n; ++i) {
            if (upper[i][k] == 0.0) continue;
            const double multiplier = upper[i][k] / upper[k][k];
            upper[i][k] = 0.0;
            for (int j = k + 1; j < n; ++j) upper[i][j] -= multiplier * upper[k][j];
            rhs[i] -= multiplier * rhs[k];
            validarVetores(upper[i], rhs);
        }
    }
    std::vector<double> x(n, 0.0);
    for (int i = n - 1; i >= 0; --i) {
        double sum = 0.0;
        for (int j = i + 1; j < n; ++j) sum += upper[i][j] * x[j];
        x[i] = (rhs[i] - sum) / upper[i][i];
        if (!std::isfinite(x[i])) throw std::runtime_error("Falha numérica na retrosubstituição.");
    }
    return x;
}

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
    validarVetores(X, Y);
    if (X.size() < 2) throw std::runtime_error("São necessários dois pontos.");
    Reta r;
    int n = X.size();

    for (int i = 0; i < n; i++) {
        r.somaX  += X[i];
        r.somaY  += Y[i];
        r.somaX2 += X[i] * X[i];
        r.somaXY += X[i] * Y[i];
    }

    double det = n * r.somaX2 - r.somaX * r.somaX;
    if (!std::isfinite(det) || std::abs(det) <= 1e-12 * std::max(std::abs(n * r.somaX2), std::abs(r.somaX * r.somaX)))
        throw std::runtime_error("Abscissas insuficientes para ajustar a reta.");
    r.a1 = (n * r.somaXY - r.somaX * r.somaY) / det;
    r.a0 = (r.somaY - r.a1 * r.somaX) / n;
    return r;
}

// R² = 1 - SQres / SQtot
//   SQres = soma de (y - yAjustado)^2
//   SQtot = soma de (y - media de y)^2
inline double calcularR2(const std::vector<double>& y, const std::vector<double>& yAjustado) {
    validarVetores(y, yAjustado);
    if (std::all_of(y.begin(), y.end(), [&](double valor) { return valor == y.front(); }))
        throw std::runtime_error("R² indefinido: dados constantes.");
    int n = y.size();

    double media = 0;
    for (int i = 0; i < n; i++) media += y[i];
    media /= n;

    double sqRes = 0, sqTot = 0;
    for (int i = 0; i < n; i++) {
        sqRes += (y[i] - yAjustado[i]) * (y[i] - yAjustado[i]);
        sqTot += (y[i] - media) * (y[i] - media);
    }
    if (sqTot == 0) throw std::runtime_error("R² indefinido: dados constantes.");
    if (!std::isfinite(sqRes) || !std::isfinite(sqTot)) throw std::runtime_error("Falha numérica no R².");
    return 1.0 - sqRes / sqTot;
}

#endif
