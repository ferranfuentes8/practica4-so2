#ifndef PARAMS_PARALELO_H
#define PARAMS_PARALELO_H

#include <stdbool.h>

// Comprueba la interfaz y devuelve H y N ya convertidos a enteros positivos.
bool validar_parametros_paralelo(int argc, char *argv[], int *hilos,
                                 int *filas_por_bloque);

#endif
