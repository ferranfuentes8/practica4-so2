#ifndef FICHERO_DATOS_H
#define FICHERO_DATOS_H

#include <stdio.h>
#include <stdbool.h>
#include "csv_functions.h"

typedef enum {
    LECTURA_ERROR = -1,
    LECTURA_FIN = 0,
    LECTURA_LINEA = 1
} EstadoLecturaDatos;

// Valida y consume la cabecera del CSV de medidas.
bool validar_cabecera_datos(FILE *fp, const char *nombre_fichero);

// Lee una línea de hasta 511 bytes terminada en '\n'; distingue error, EOF y línea disponible.
// Si el flujo se comparte entre hilos, el llamador debe proteger el bloque entero.
EstadoLecturaDatos leer_linea_datos(FILE *fp, const char *nombre_fichero,
                                    long num_linea, char linea[MAX_LINEA]);

#endif
