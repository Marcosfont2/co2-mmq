#!/bin/sh
# Baixa a série mensal de CO2 de Mauna Loa (NOAA) para data/raw/
URL="https://gml.noaa.gov/webdata/ccgg/trends/co2/co2_mm_mlo.txt"
DESTINO="data/raw/co2_mm_mlo.txt"

mkdir -p data/raw

if command -v curl > /dev/null 2>&1; then
    curl -L -f -o "$DESTINO" "$URL" || exit 1
elif command -v wget > /dev/null 2>&1; then
    wget -O "$DESTINO" "$URL" || exit 1
else
    echo "Instale curl ou wget, ou baixe o arquivo manualmente em:"
    echo "$URL"
    echo "e salve como $DESTINO"
    exit 1
fi

date +%Y-%m-%d > data/raw/baixado_em.txt
echo "Arquivo salvo em $DESTINO (baixado em $(cat data/raw/baixado_em.txt))"
