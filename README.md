# Trabalho da Unidade 3 — Cálculo Numérico (MMQ com dados de CO₂)

Ajuste por Mínimos Quadrados da concentração anual de CO₂ de Mauna Loa, NOAA, em C++17. O projeto trata a série mensal e calcula os seis modelos exigidos: linear, exponencial, logarítmico, potência, geométrico e quadrático. Exporta tabelas de cálculo, R² e previsões para o dashboard e a análise do grupo.

## Como rodar

Execute os comandos na raiz deste repositório. É necessário ter `g++` com suporte a C++17 e `make`. Os cálculos usam apenas a biblioteca padrão de C++.

O arquivo bruto já está em `data/raw/`, portanto não é necessário baixar os dados novamente:

```sh
make tudo
```

Isso compila os programas em `bin/`, gera `data/co2_anual.csv` e grava os resultados em `resultados/`. O padrão é prever os próximos **10 anos após o último ano completo**.

Para mudar a quantidade de anos:

```sh
make ajustes ANOS=5
```

Os passos também podem ser executados separadamente:

```sh
make dados
make ajustes
./bin/ajustes 10
```

O argumento de `ajustes` é opcional e deve ser um inteiro positivo. Sem argumento, são usados 10 anos. Os arquivos de saída são sobrescritos a cada execução.

Para atualizar explicitamente o arquivo bruto a partir da NOAA (requer internet e `curl` ou `wget`):

```sh
make baixar
make tudo
```

O download não é feito automaticamente durante os cálculos. Atualizar a fonte pode alterar os dados e resultados.

Sem `make`:

```sh
g++ -std=c++17 -Wall -Wextra -O2 src/limpar_dados.cpp -o limpar_dados
g++ -std=c++17 -Wall -Wextra -O2 src/ajustes.cpp -o ajustes
./limpar_dados
./ajustes 10
```

## Dados e tratamento

A fonte é a série mensal de CO₂ de Mauna Loa, disponível em:
<https://gml.noaa.gov/webdata/ccgg/trends/co2/co2_mm_mlo.txt>.

Foi mantida a fonte já escolhida pelo grupo. O enunciado também sugere Climate Watch, SEEG e NASA. A origem da amostra e sua descrição estão no cabeçalho do arquivo bruto.

O tratamento usa a coluna de média mensal, em ppm, e calcula a média aritmética dos 12 meses de cada ano. Anos sem 12 médias mensais válidas são descartados. A própria NOAA informa que há meses interpolados: por isso, 12 médias válidas não significam necessariamente 12 meses medidos diretamente. Valores negativos de média representam meses sem valor válido. Meses repetidos, meses fora de 1–12 e registros inválidos são rejeitados.

Na amostra versionada, são mantidos **67 anos, de 1959 a 2025**. Os anos 1958 e 2026 estão incompletos. A variável temporal é sempre `t = ano − primeiroAno + 1`, inclusive para as previsões; com essa amostra, o horizonte padrão é 2026–2035.

## Modelos e coeficientes

Nas fórmulas exportadas, `x` representa `t`. Os quatro modelos existentes mantêm sua convenção de coeficientes, que pode trocar os nomes `a` e `b` em relação aos slides sem alterar a curva.

| Modelo | Curva | X | Y | a | b |
|---|---|---|---|---|---|
| Linear | y = a + b·t | t | y | a0 | a1 |
| Exponencial | y = a·e^(b·t) | t | ln(y) | exp(a0) | a1 |
| Logarítmico | y = a + b·ln(t) | ln(t) | y | a0 | a1 |
| Potência | y = a·t^b | ln(t) | ln(y) | exp(a0) | a1 |
| Geométrico | y = b·a^t | t | ln(y) | exp(a1) | exp(a0) |

`a0` e `a1` são os coeficientes da reta `Y = a0 + a1·X`, calculados pelo sistema normal 2×2. Exponencial e geométrico são a mesma família de curvas: mudam apenas os parâmetros. Seus resultados devem coincidir, salvo arredondamentos.

O quadrático usa `y = a + b·t + c·t²`. Seu sistema normal é:

```text
n·a    + Σt·b   + Σt²·c = Σy
Σt·a   + Σt²·b  + Σt³·c = Σ(t·y)
Σt²·a  + Σt³·b  + Σt⁴·c = Σ(t²·y)
```

A solução usa eliminação de Gauss com pivoteamento parcial e substituição regressiva, adaptada da implementação em `Calc_Numerico_uni2/src/gauss.cpp`. Não são usadas bibliotecas de terceiros para resolver o sistema ou ajustar os modelos.

## R² e tabelas

São apresentados dois critérios, com as escalas identificadas:

- **R2_original:** `1 − Σ(y − ŷ)² / Σ(y − média(y))²`, sempre na escala original em ppm. Permite comparar os seis modelos na mesma escala.
- **R2_aula:** `SQReg/SQTot`, seguindo os slides. Para exponencial, potência e geométrico, usa `ln(y)` e a reta ajustada nessa escala. Para linear, logarítmico e quadrático, usa a escala original.

Nos ajustes exponencial, potência e geométrico, minimizar os resíduos de `ln(y)` não equivale a minimizar os resíduos na escala original. Os dois R², portanto, podem ser diferentes. R² original negativo é possível e não é truncado. Dados constantes têm R² indefinido e são rejeitados.

Os arquivos gerados em `resultados/` são:

- `tabela_<modelo>.csv`: uma linha por ano e uma linha `SOMA` ao final. Preserva as colunas `ano,t,y,X,Y,X2,XY,y_ajustado,erro2,desvio2` e acrescenta `Y_ajustado,SQReg_aula,SQTot_aula`. A tabela quadrática também contém `t2,t3,t4,ty,t2y`, necessários para conferir o sistema. `erro2` e `desvio2` usam a escala original; as parcelas com sufixo `_aula` usam a escala indicada acima.
- `resumo_ajustes.csv`: os seis modelos, com `modelo,formula,a,b,c,R2_original,R2_aula`. O campo `c` fica vazio nos cinco modelos linearizáveis.
- `resumo_linearizaveis.csv`: mantém o formato anterior com os cinco modelos linearizáveis e `R2_original,R2_linearizado`.
- `previsoes.csv`: `modelo,ano,t,y_previsto`, com uma linha por modelo e ano futuro. O padrão gera 60 linhas de previsões.

Para construir os gráficos do dashboard, use `ano` no eixo horizontal, `y` para os valores observados e `y_ajustado` para a curva. **Ignore a linha `SOMA`** ao ler as tabelas como séries. A análise e a escolha do modelo devem considerar também as previsões, além do R².

## Verificação

Os testes usam C++ e Python 3, somente com suas bibliotecas padrão:

```sh
make testar
```

Eles verificam os cálculos, casos conhecidos, exportações e tratamento de entradas inválidas. As execuções de integração usam diretórios temporários para não substituir os dados do projeto.

Para remover apenas os executáveis gerados:

```sh
make clean
```
