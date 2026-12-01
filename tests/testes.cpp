#include "../src/mmq.hpp"
#include <cassert>
#include <iostream>

int main() {
    auto x = resolverGauss({{0, 2}, {1, 3}}, {4, 7});
    assert(std::abs(x[0] - 1) < 1e-10);
    assert(std::abs(x[1] - 2) < 1e-10);
    bool rejeitou = false;
    try { resolverGauss({{1, 2}, {2, 4}}, {3, 6}); }
    catch (const std::runtime_error&) { rejeitou = true; }
    assert(rejeitou);
    rejeitou = false;
    try { ajustarReta({1, 1, 1}, {1, 2, 3}); }
    catch (const std::runtime_error&) { rejeitou = true; }
    assert(rejeitou);
    rejeitou = false;
    try { calcularR2({1, 2}, {1}); }
    catch (const std::runtime_error&) { rejeitou = true; }
    assert(rejeitou);
    auto reta = ajustarReta({1, 2, 3, 4}, {3, 5, 6, 8});
    assert(std::abs(reta.a0 - 1.5) < 1e-10);
    assert(std::abs(reta.a1 - 1.6) < 1e-10);
    std::cout << "Testes numéricos passaram.\n";
}
