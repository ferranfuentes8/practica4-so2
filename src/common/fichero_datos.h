/*
 * Interfaz común para validar la cabecera y leer filas del fichero de medidas.
 */
#ifndef FICHERO_DATOS_H
#define FICHERO_DATOS_H

#include <stdio.h>
#include <stdbool.h>
#include "csv_functions.h"

typedef enum {
    LECTURA_ERROR = -1,  // Error de lectura o línea que incumple el formato de entrada.
    LECTURA_FIN = 0,     // EOF normal, sin una nueva línea disponible.
    LECTURA_LINEA = 1    // Se ha leído una línea completa y terminada en '\n'.
} EstadoLecturaDatos;

// Valida y consume la primera línea del CSV; deja el flujo listo para la primera fila.
bool validar_cabecera_datos(FILE *fp, const char *nombre_fichero);

// Lee una línea de hasta 511 bytes terminada en '\n'; distingue error, EOF y línea disponible.
// No protege el flujo: si varios hilos comparten FILE *, el llamador debe serializar
// todas las lecturas que forman un bloque, no solo cada llamada individual.
EstadoLecturaDatos leer_linea_datos(FILE *fp, const char *nombre_fichero,
                                    long num_linea, char linea[MAX_LINEA]);

#endif
