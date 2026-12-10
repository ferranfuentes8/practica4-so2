#ifndef PARAMS_H
#define PARAMS_H

#include <stdio.h>

// Valida los argumentos de entrada y abre los ficheros en modo lectura.
// Devuelve 1 si todo es correcto, 0 en caso de error.
int validar_parametros(int argc, char *argv[], FILE **fp_catalogo, FILE **fp_datos);

#endif
