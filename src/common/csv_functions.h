/*
 * Funciones comunes para procesar las líneas CSV usadas por el catálogo
 * y por los ficheros de medidas.
 */
#ifndef CSV_FUNCTIONS_H
#define CSV_FUNCTIONS_H

#include <stdbool.h>

#define MAX_LINEA 512  // Búfer de 512 bytes: admite como máximo 511 caracteres y '\0'.

// Elimina uno o más '\n' finales; no modifica otros espacios ni el carácter '\r'.
void limpiar_salto_linea(char *linea);

// Divide la línea en campos separados por comas, conservando campos vacíos.
// Modifica linea sustituyendo las comas por '\0'; devuelve columnas o -1 si sobran.
int separar_columnas_csv(char *linea, char **campos, int max_cols);

// Convierte un entero decimal completo, sin espacios y dentro del rango de int.
// Devuelve false si el formato o el rango no son válidos; no cambia *resultado en ese caso.
bool parsear_entero_estricto(const char *str, int *resultado);

// Convierte notación decimal de base 10; rechaza valores no finitos y fuera de rango.
// Devuelve false si el formato o el rango no son válidos; no cambia *resultado en ese caso.
bool parsear_double_estricto(const char *str, double *resultado);

#endif
