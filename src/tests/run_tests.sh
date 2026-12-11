<<<<<<< HEAD
#!/bin/sh
# Compila y ejecuta las pruebas unitarias y de integración del directorio src.
set -eu

cd "$(dirname "$0")/.."
CC=${CC:-gcc}
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/p4-tests.XXXXXX")

cleanup() {
    rm -f "$tmpdir/test_csv" "$tmpdir/test_dates" "$tmpdir/test_reads" \
        "$tmpdir/test_rows" "$tmpdir/test_parallel_state"
    rmdir "$tmpdir"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

flags="-Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L"
includes="-Icommon -Iimplementaciones/secuencial -Iimplementaciones/paralelo"

$CC $flags $includes tests/test_csv_functions.c common/csv_functions.c \
    -o "$tmpdir/test_csv"
$CC $flags $includes tests/test_date_validation.c \
    implementaciones/secuencial/fichero_datos_secuencial.c common/*.c \
    -o "$tmpdir/test_dates"
$CC $flags $includes tests/test_read_errors.c \
    implementaciones/secuencial/fichero_datos_secuencial.c common/*.c \
    -o "$tmpdir/test_reads"
$CC $flags $includes tests/test_procesamiento_fila.c \
    common/procesamiento_fila.c common/csv_functions.c \
    -o "$tmpdir/test_rows"
$CC $flags $includes tests/test_paralelo_estado.c \
    implementaciones/paralelo/estado_paralelo.c common/fichero_datos.c \
    common/procesamiento_fila.c common/csv_functions.c -pthread \
    -o "$tmpdir/test_parallel_state"

"$tmpdir/test_csv"
"$tmpdir/test_dates"
"$tmpdir/test_reads"
"$tmpdir/test_rows"
"$tmpdir/test_parallel_state"
CC="$CC" sh tests/test_paralelo.sh
echo "Todas las pruebas unitarias y de integración han pasado."
=======
#!/bin/bash
BIN="../secuencial"
CAT="../../data/catalogo.csv"
DATOS_OK="valid_solo_cabecera.csv"
OK=0
FAIL=0

echo "=== PROVANT CASOS VÀLIDS ==="
for f in valid_*.csv; do
    $BIN "$CAT" "$f" > /dev/null 2>&1
    if [ $? -eq 0 ]; then
        echo "[PASS] $f"
        ((OK++))
    else
        echo "[FAIL] $f (hauria d'haver retornat 0)"
        ((FAIL++))
    fi
done

echo -e "\n=== PROVANT CASOS D'ERROR EN DADES ==="
for f in err_*.csv; do
    [[ "$f" == err_cat_* ]] && continue
    $BIN "$CAT" "$f" > /dev/null 2>&1
    if [ $? -ne 0 ]; then
        echo "[PASS] $f"
        ((OK++))
    else
        echo "[FAIL] $f (hauria d'haver fallat!)"
        ((FAIL++))
    fi
done

echo -e "\n=== PROVANT CASOS D'ERROR EN CATÀLEG ==="
for f in err_cat_*.csv; do
    $BIN "$f" "$DATOS_OK" > /dev/null 2>&1
    if [ $? -ne 0 ]; then
        echo "[PASS] $f"
        ((OK++))
    else
        echo "[FAIL] $f (hauria d'haver fallat!)"
        ((FAIL++))
    fi
done

echo -e "\nRESUM: $OK passats | $FAIL fallats"
>>>>>>> 1a14e96 (Anadir bateria de tests y validacion estricta de columnas CSV)
