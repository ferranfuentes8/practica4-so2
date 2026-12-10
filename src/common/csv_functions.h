#ifndef CSV_FUNCTIONS_H
#define CSV_FUNCTIONS_H

#include <stdbool.h>

#define MAX_LINEA 512

// Elimina los caracteres de salto de línea (\n) al final de una cadena.
void limpiar_salto_linea(char *linea);

// Separa una línea CSV por comas SIN usar strtok (para no perder campos vacíos).
// Devuelve el número de columnas encontradas, o -1 si hay más de max_cols.
// Al final de la ejecución, habrá cambiado las comas encontradas por el carácter \0
int separar_columnas_csv(char *linea, char **campos, int max_cols);

// Convierte un entero decimal completo, sin espacios y dentro del rango de int.
bool parsear_entero_estricto(const char *str, int *resultado);

// Convierte notación decimal de base 10; rechaza valores no finitos y fuera de rango.
bool parsear_double_estricto(const char *str, double *resultado);

#endif
