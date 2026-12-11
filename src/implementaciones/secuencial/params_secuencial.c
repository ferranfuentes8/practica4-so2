/*
 * Valida la interfaz de línea de comandos secuencial y abre los dos CSV.
 */
#include "params_secuencial.h"
#include <string.h>
#include <errno.h>

int validar_parametros(int argc, char *argv[], FILE **fp_catalogo, FILE **fp_datos) {
    // La versión secuencial recibe únicamente las rutas del catálogo y de medidas.
    if (argc != 3) {
        fprintf(stderr, "Error: Número de argumentos incorrecto.\n");
        fprintf(stderr, "Uso: %s <catalogo.csv> <datos.csv>\n", argv[0]);
        return 0;
    }

    // Rechaza rutas vacías antes de llamar a fopen.
    if (argv[1][0] == '\0' || argv[2][0] == '\0') {
        fprintf(stderr, "Error: Las rutas de los ficheros no pueden estar vacías.\n");
        return 0;
    }

    // Abre primero el catálogo; si falla, aún no hay otro flujo que cerrar.
    *fp_catalogo = fopen(argv[1], "r");
    if (*fp_catalogo == NULL) {
        fprintf(stderr, "Error al abrir el fichero de catálogo '%s': %s\n",
                argv[1], strerror(errno));
        return 0;
    }

    // Si falla la segunda apertura, cierra el primer flujo para no dejarlo abierto.
    *fp_datos = fopen(argv[2], "r");
    if (*fp_datos == NULL) {
        fprintf(stderr, "Error al abrir el fichero de datos '%s': %s\n",
                argv[2], strerror(errno));
        fclose(*fp_catalogo);
        *fp_catalogo = NULL;
        return 0;
    }

    return 1;
}
