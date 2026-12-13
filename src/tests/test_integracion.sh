#!/bin/bash

cd "$(dirname "$0")" || exit 1

if [ -z "$1" ]; then
    echo "Uso: $0 \"<binario> [args_extra]\""
    exit 1
fi

read -r BIN EXTRA_ARGS <<< "$1"
CAT="../../data/catalogo.csv"
DATOS_OK="valid_solo_cabecera.csv"
OK=0
FAIL=0

echo "=== PROBANDO: $BIN $EXTRA_ARGS ==="

for f in valid_*.csv; do
    if ERR=$($BIN "$CAT" "$f" $EXTRA_ARGS 2>&1 >/dev/null); then
        ((OK++))
    else
        echo "[FAIL] $f -> $ERR"
        ((FAIL++))
    fi
done

for f in err_*.csv; do
    [[ "$f" == err_cat_* ]] && continue
    if ! $BIN "$CAT" "$f" $EXTRA_ARGS > /dev/null 2>&1; then
        ((OK++))
    else
        echo "[FAIL] $f (debería haber fallado)"
        ((FAIL++))
    fi
done

for f in err_cat_*.csv; do
    if ! $BIN "$f" "$DATOS_OK" $EXTRA_ARGS > /dev/null 2>&1; then
        ((OK++))
    else
        echo "[FAIL] $f (debería haber fallado)"
        ((FAIL++))
    fi
done

echo "RESUMEN ($BIN): $OK passats | $FAIL fallats"
[ $FAIL -eq 0 ]
