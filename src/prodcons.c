#include <stdio.h>
#include <stdlib.h>
#include "catalogo.h"
#include "impresion_resultado.h"
#include "params_prodcons.h"
#include "prodcons_workers.h"

int main(int argc, char *argv[]) {
    FILE *fp_catalogo = NULL;
    FILE *fp_datos = NULL;
    int h = 0;
    size_t n = 0;
    size_t b = 0;

    // 1. Validar argumentos (catalogo, datos, H, N, B) y abrir ficheros.
    if (!validar_parametros_prodcons(argc, argv, &fp_catalogo, &fp_datos, &h, &n, &b)) {
        return EXIT_FAILURE;
    }

    // 2. Cargar el catálogo en memoria de forma secuencial.
    int k = 0;
    SensorStats *catalogo = cargar_catalogo(fp_catalogo, argv[1], &k);
    fclose(fp_catalogo);

    if (catalogo == NULL) {
        fclose(fp_datos);
        return EXIT_FAILURE;
    }

    // 3. Ejecutar el esquema productor-consumidor mediante monitor.
    bool ok = procesar_fichero_datos_prodcons(fp_datos, argv[2], catalogo, k, h, n, b);
    fclose(fp_datos);

    if (!ok) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }

    // 4. Validar invariantes e imprimir la tabla TSV ordenada por ID ascendente.
    if (!imprimir_resultados(catalogo, k)) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }

    liberar_catalogo(catalogo, k);
    return EXIT_SUCCESS;
}
