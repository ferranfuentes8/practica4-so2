#!/bin/sh
# Pruebas de integración de la interfaz, el resultado y los errores de paralelo.
set -eu

cd "$(dirname "$0")/.."
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/p4-paralelo.XXXXXX")

cleanup() {
    rm -f "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" "$tmpdir/esperado.tsv" \
        "$tmpdir/actual.tsv" "$tmpdir/stdout" "$tmpdir/stderr" \
        "$tmpdir/cabecera.tsv" "$tmpdir/cabecera_sola.csv" \
        "$tmpdir/cabecera_invalida.csv" "$tmpdir/id_invalido.csv" \
        "$tmpdir/fecha_invalida.csv" "$tmpdir/numero_invalido.csv" \
        "$tmpdir/columnas_invalidas.csv" "$tmpdir/catalogo_invalido.csv" \
        "$tmpdir/sin_salto_final.csv" "$tmpdir/medidas_vacias.csv" \
        "$tmpdir/fila_demasiado_larga.csv"
    rmdir "$tmpdir"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

printf '%s\n' \
    'ID,CODI_EOI,ESTACION,MAGNITUD,CONTAMINANTE,UNIDAD' \
    '0,CODE0,Station0,1,NO2,u' \
    '1,CODE1,Station1,2,O3,u' \
    '2,CODE2,Station2,3,SO2,u' > "$tmpdir/catalogo.csv"

{
    printf 'ID,FECHA'
    hora=1
    while [ "$hora" -le 24 ]; do
        printf ',H%02d' "$hora"
        hora=$((hora + 1))
    done
    printf '\n'
} > "$tmpdir/medidas.csv"

escribir_fila() {
    sensor_id=$1
    fecha=$2
    shift 2
    cantidad_valores=$#
    printf '%s,%s' "$sensor_id" "$fecha" >> "$tmpdir/medidas.csv"
    for valor do
        printf ',%s' "$valor" >> "$tmpdir/medidas.csv"
    done
    while [ "$cantidad_valores" -lt 24 ]; do
        printf ',' >> "$tmpdir/medidas.csv"
        cantidad_valores=$((cantidad_valores + 1))
    done
    printf '\n' >> "$tmpdir/medidas.csv"
}

# Fechas fuera de orden, extremos empatados, sensor sin datos y valor cero.
escribir_fila 0 2024-01-02 5 -2
escribir_fila 0 2024-01-01 5 -2 5 -2
escribir_fila 1 2024-01-02
escribir_fila 2 2024-01-01 0 -0

printf 'ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\tMAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n' \
    > "$tmpdir/esperado.tsv"
printf '0\tCODE0\t1\tu\t-2.000\t2024-01-01\t02\t5.000\t2024-01-01\t01\t6\t42\n' \
    >> "$tmpdir/esperado.tsv"
printf '1\tCODE1\t2\tu\tNA\tNA\tNA\tNA\tNA\tNA\t0\t24\n' \
    >> "$tmpdir/esperado.tsv"
printf '2\tCODE2\t3\tu\t0.000\t2024-01-01\t01\t0.000\t2024-01-01\t01\t2\t22\n' \
    >> "$tmpdir/esperado.tsv"

./secuencial "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" > "$tmpdir/actual.tsv"
cmp "$tmpdir/esperado.tsv" "$tmpdir/actual.tsv"

comprobar_configuracion() {
    ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" "$1" "$2" \
        > "$tmpdir/actual.tsv"
    cmp "$tmpdir/esperado.tsv" "$tmpdir/actual.tsv"
}

# Las diez configuraciones indicadas para la práctica.
comprobar_configuracion 1 1
comprobar_configuracion 1 100
comprobar_configuracion 1 1000
comprobar_configuracion 2 1
comprobar_configuracion 2 10
comprobar_configuracion 2 100
comprobar_configuracion 2 1000
comprobar_configuracion 4 1
comprobar_configuracion 4 100
comprobar_configuracion 4 1000

# Caso sin filas: una cabecera válida produce únicamente la cabecera TSV.
head -n 1 "$tmpdir/medidas.csv" > "$tmpdir/cabecera_sola.csv"
printf 'ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\tMAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n' \
    > "$tmpdir/cabecera.tsv"
./paralelo "$tmpdir/catalogo.csv" "$tmpdir/cabecera_sola.csv" 2 10 \
    > "$tmpdir/actual.tsv"
cmp "$tmpdir/cabecera.tsv" "$tmpdir/actual.tsv"

expect_failure_without_output() {
    if "$@" > "$tmpdir/stdout" 2> "$tmpdir/stderr"; then
        echo "Se esperaba que fallara: $*" >&2
        exit 1
    fi
    if [ -s "$tmpdir/stdout" ] || [ ! -s "$tmpdir/stderr" ]; then
        echo "La ejecución fallida produjo salida inesperada: $*" >&2
        exit 1
    fi
}

# Uso incorrecto, H/N no positivos o no enteros y ficheros inaccesibles.
expect_failure_without_output ./paralelo
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 0 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" -1 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 1.5 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" abc 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 999999999999999999999 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 1 0
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 1 -2
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 1 2.5
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas.csv" 1 999999999999999999999
expect_failure_without_output ./paralelo "$tmpdir/no-existe.csv" "$tmpdir/medidas.csv" 1 1
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/no-existe.csv" 1 1

# Cabecera, catálogo, columnas, ID, fecha, valor y terminador de fila inválidos.
sed '1s/H01/H00/' "$tmpdir/medidas.csv" > "$tmpdir/cabecera_invalida.csv"
sed '2s/^0,/x,/' "$tmpdir/medidas.csv" > "$tmpdir/id_invalido.csv"
sed '2s/2024-01-02/2024-02-30/' "$tmpdir/medidas.csv" > "$tmpdir/fecha_invalida.csv"
sed '2s/,5,-2/,NaN,-2/' "$tmpdir/medidas.csv" > "$tmpdir/numero_invalido.csv"
sed '2s/,$//' "$tmpdir/medidas.csv" > "$tmpdir/columnas_invalidas.csv"
sed '2s/^0,/1,/' "$tmpdir/catalogo.csv" > "$tmpdir/catalogo_invalido.csv"
size=$(wc -c < "$tmpdir/medidas.csv")
head -c "$((size - 1))" "$tmpdir/medidas.csv" > "$tmpdir/sin_salto_final.csv"
: > "$tmpdir/medidas_vacias.csv"
head -n 1 "$tmpdir/medidas.csv" > "$tmpdir/fila_demasiado_larga.csv"
printf '0,2024-01-01,' >> "$tmpdir/fila_demasiado_larga.csv"
caracteres=0
while [ "$caracteres" -lt 600 ]; do
    printf '1' >> "$tmpdir/fila_demasiado_larga.csv"
    caracteres=$((caracteres + 1))
done
printf '\n' >> "$tmpdir/fila_demasiado_larga.csv"

expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/cabecera_invalida.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo_invalido.csv" "$tmpdir/medidas.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/id_invalido.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/fecha_invalida.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/numero_invalido.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/columnas_invalidas.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/sin_salto_final.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/fila_demasiado_larga.csv" 2 10
expect_failure_without_output ./paralelo "$tmpdir/catalogo.csv" "$tmpdir/medidas_vacias.csv" 2 10

# Integra la prueba real incluida en el repositorio, además de la fixture pequeña.
./secuencial ../data/catalogo.csv ../data/XVPCA_small.csv > "$tmpdir/actual.tsv"
./paralelo ../data/catalogo.csv ../data/XVPCA_small.csv 4 1 > "$tmpdir/stdout"
cmp "$tmpdir/actual.tsv" "$tmpdir/stdout"
