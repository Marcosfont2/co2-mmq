# Trabalho da Unidade 3 — Cálculo Numérico (MMQ com dados de CO₂)

Ajuste por Mínimos Quadrados da concentração anual de CO₂ (Mauna Loa, NOAA), em C++.
Este repositório contém:

- download, limpeza e agrupamento anual dos dados;
- os ajustes **linear, exponencial, logarítmico e potência**, com tabelas de cálculo e R².

O ajuste **quadrático** (sistema 3×3 com Gauss ou LU) ainda não foi feito.

## Como rodar

Precisa de `g++` (C++17) e `make`. O arquivo bruto já está em `data/raw/`, então basta:

```
make dados ajustes   # gera data/co2_anual.csv e as tabelas em resultados/
```

Sem `make` (Windows, por exemplo):

```
g++ -std=c++17 src/limpar_dados.cpp -o limpar_dados
g++ -std=c++17 src/ajustes.cpp -o ajustes
./limpar_dados
./ajustes
```

## Como cada ajuste vira uma reta

| Modelo | Curva | X | Y | a | b |
|---|---|---|---|---|---|
| Linear | y = a + b·x | x | y | a0 | a1 |
| Exponencial | y = a·e^(b·x) | x | ln y | e^a0 | a1 |
| Logarítmico | y = a + b·ln x | ln x | y | a0 | a1 |
| Potência | y = a·x^b | ln x | ln y | e^a0 | a1 |

`a0` e `a1` são os coeficientes da reta `Y = a0 + a1·X`, obtida pelo sistema normal 2×2 (`src/mmq.hpp`).

## Saídas

- `resultados/tabela_<modelo>.csv`: uma linha por ano com `t, y, X, Y, X², XY, y_ajustado, erro², desvio²`, e uma linha `SOMA` no final com os somatórios do sistema normal.
- `resultados/resumo_linearizaveis.csv`: `a`, `b` e R² de cada modelo.

## Decisões de projeto

- **R² na escala original:** `R² = 1 − Σ(y − ŷ)² / Σ(y − ȳ)²`. O R² na escala linearizada sai numa coluna à parte, só como informação.
- **Anos incompletos são descartados**
- **Ajuste geométrico ficou de fora** por falta de certeza sobre a definição usada na disciplina (y = a·bˣ, equivalente ao exponencial, ou y = a·xᵇ, equivalente ao de potência). Precisa tirar essa dúvida, mas basta acrescentar uma função em `src/ajustes.cpp`.

Para quem faz o ajuste quadrático, dá para reutilizar `calcularR2()` de `src/mmq.hpp`.
