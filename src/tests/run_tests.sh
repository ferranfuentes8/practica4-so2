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

# Pruebas de integración extremo a extremo con ficheros CSV en los 3 binarios:
bash tests/test_integracion.sh "../secuencial"
bash tests/test_integracion.sh "../paralelo 4 8"
bash tests/test_integracion.sh "../prodcons 4 8 4"

echo "Todas las pruebas unitarias y de integración han pasado."
