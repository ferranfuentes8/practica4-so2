#ifndef PARAMS_PRODCONS_H
#define PARAMS_PRODCONS_H

#include <stdio.h>
#include <stddef.h>

// Valida que se reciban exactamente 5 parámetros (<catalogo.csv> <datos.csv> <H> <N> <B>),
// comprueba que H, N y B sean enteros mayores a 1 y abre los ficheros en modo lectura.
// Devuelve 1 en caso de éxito y 0 si hay error (dejando los ficheros cerrados).
int validar_parametros_prodcons(int argc, char *argv[],
                                FILE **fp_catalogo, FILE **fp_datos,
                                int *h, size_t *n, size_t *b);

#endif
