/*
 * Interfaz de validación de la línea de comandos de paralelo.
 */
#ifndef PARAMS_PARALELO_H
#define PARAMS_PARALELO_H

#include <stdbool.h>

// Espera argc == 5 y comprueba la interfaz, H y N como enteros positivos.
// En caso de error escribe el uso o el argumento que no se pudo aceptar.
bool validar_parametros_paralelo(int argc, char *argv[], int *hilos,
                                 int *filas_por_bloque);

#endif
