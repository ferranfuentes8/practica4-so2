/*
 * Interfaz del recorrido de datos usado exclusivamente por el ejecutable secuencial.
 */
#ifndef FICHERO_DATOS_SECUENCIAL_H
#define FICHERO_DATOS_SECUENCIAL_H

#include <stdio.h>
#include <stdbool.h>
#include "catalogo.h"

// Valida y consume la cabecera, procesa todas las filas y modifica catalogo.
// Devuelve false ante una cabecera, lectura o fila inválida.
bool procesar_fichero_datos_secuencial(FILE *fp, const char *nombre_fichero,
                                       SensorStats *catalogo, int k);

#endif
