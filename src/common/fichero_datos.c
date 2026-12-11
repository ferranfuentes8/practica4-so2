/*
 * Lectura compartida del CSV de medidas. Comprueba límites y errores de flujo
 * y valida la cabecera antes de que una implementación procese las filas.
 */
#include "fichero_datos.h"
#include <string.h>

#define COLS_DATOS 26

// Lee una fila completa; EOF normal y cualquier lectura/formato incompleto tienen estados distintos.
EstadoLecturaDatos leer_linea_datos(FILE *fp, const char *nombre_fichero,
                                    long num_linea, char linea[MAX_LINEA]) {
    if (fgets(linea, MAX_LINEA, fp) == NULL) {
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer el fichero de datos '%s' (línea %ld).\n",
                    nombre_fichero, num_linea);
            return LECTURA_ERROR;
        }
        return LECTURA_FIN;
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error al leer el fichero de datos '%s' (línea %ld).\n",
                nombre_fichero, num_linea);
        return LECTURA_ERROR;
    }

    if (strchr(linea, '\n') == NULL) {
        // Aclara si se alcanzó EOF justo al llenar el búfer o si la línea continúa.
        int siguiente = feof(fp) ? EOF : fgetc(fp);
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer el fichero de datos '%s' (línea %ld).\n",
                    nombre_fichero, num_linea);
            return LECTURA_ERROR;
        }
        if (siguiente != EOF) {
            fprintf(stderr, "Error en '%s' (línea %ld): la línea supera los 511 bytes.\n",
                    nombre_fichero, num_linea);
        } else {
            fprintf(stderr, "Error en '%s' (línea %ld): la línea no termina con '\\n'.\n",
                    nombre_fichero, num_linea);
        }
        return LECTURA_ERROR;
    }

    return LECTURA_LINEA;
}

// Comprueba las 26 columnas de la cabecera y deja el flujo tras su salto de línea.
bool validar_cabecera_datos(FILE *fp, const char *nombre_fichero) {
    char linea[MAX_LINEA];
    EstadoLecturaDatos estado = leer_linea_datos(fp, nombre_fichero, 1, linea);

    if (estado == LECTURA_FIN) {
        fprintf(stderr, "Error en '%s': el fichero de datos está vacío.\n", nombre_fichero);
        return false;
    }
    if (estado == LECTURA_ERROR) {
        return false;
    }

    limpiar_salto_linea(linea);

    char *campos[COLS_DATOS];
    if (separar_columnas_csv(linea, campos, COLS_DATOS) != COLS_DATOS) {
        fprintf(stderr, "Error en '%s' (línea 1): cabecera inválida (se esperaban %d columnas).\n",
                nombre_fichero, COLS_DATOS);
        return false;
    }

    if (strcmp(campos[0], "ID") != 0 || strcmp(campos[1], "FECHA") != 0) {
        fprintf(stderr, "Error en '%s' (línea 1): las primeras columnas deben ser ID y FECHA.\n",
                nombre_fichero);
        return false;
    }

    char etiqueta_esperada[8];
    for (int h = 1; h <= 24; h++) {
        snprintf(etiqueta_esperada, sizeof(etiqueta_esperada), "H%02d", h);
        if (strcmp(campos[h + 1], etiqueta_esperada) != 0) {
            fprintf(stderr, "Error en '%s' (línea 1): se esperaba columna '%s' y se encontró '%s'.\n",
                    nombre_fichero, etiqueta_esperada, campos[h + 1]);
            return false;
        }
    }

    return true;
}
