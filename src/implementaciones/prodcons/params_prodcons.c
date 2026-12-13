#include "params_prodcons.h"
#include "csv_functions.h"
#include <string.h>
#include <errno.h>

int validar_parametros_prodcons(int argc, char *argv[],
                                FILE **fp_catalogo, FILE **fp_datos,
                                int *h, size_t *n, size_t *b) {
    // Se esperan 5 argumentos: catalogo, datos, H (consumidores), N (filas/bloque) y B (capacidad).
    if (argc != 6) {
        fprintf(stderr, "Error: Número de argumentos incorrecto.\n");
        fprintf(stderr, "Uso: %s <catalogo.csv> <datos.csv> <H> <N> <B>\n", argv[0]);
        return 0;
    }

    // Rechaza rutas vacías antes de intentar abrir los ficheros.
    if (argv[1][0] == '\0' || argv[2][0] == '\0') {
        fprintf(stderr, "Error: Las rutas de los ficheros no pueden estar vacías.\n");
        return 0;
    }

    // Parseo de los parámetros numéricos de concurrencia y dimensionado.
    int h_val = 0, n_val = 0, b_val = 0;
    if (!parsear_entero_estricto(argv[3], &h_val) || h_val <= 0) {
        fprintf(stderr, "Error: El número de consumidores H debe ser un entero >= 1.\n");
        return 0;
    }
    if (!parsear_entero_estricto(argv[4], &n_val) || n_val <= 0) {
        fprintf(stderr, "Error: El tamaño de bloque N debe ser un entero >= 1.\n");
        return 0;
    }
    if (!parsear_entero_estricto(argv[5], &b_val) || b_val <= 0) {
        fprintf(stderr, "Error: La capacidad del búfer B debe ser un entero >= 1.\n");
        return 0;
    }

    // Apertura del fichero de catálogo.
    *fp_catalogo = fopen(argv[1], "r");
    if (*fp_catalogo == NULL) {
        fprintf(stderr, "Error al abrir el fichero de catálogo '%s': %s\n",
                argv[1], strerror(errno));
        return 0;
    }

    // Apertura del fichero de medidas; si falla, cerramos el catálogo ya abierto.
    *fp_datos = fopen(argv[2], "r");
    if (*fp_datos == NULL) {
        fprintf(stderr, "Error al abrir el fichero de datos '%s': %s\n",
                argv[2], strerror(errno));
        fclose(*fp_catalogo);
        *fp_catalogo = NULL;
        return 0;
    }

    *h = h_val;
    *n = (size_t)n_val;
    *b = (size_t)b_val;
    return 1;
}
