/*
 * Interfaz de validación de argumentos y apertura de ficheros para secuencial.
 */
#ifndef PARAMS_H
#define PARAMS_H

#include <stdio.h>

// Espera argc == 3 y abre argv[1] y argv[2] en modo lectura.
// Devuelve 1 con ambos FILE* listos; devuelve 0 y cierra el catálogo si falla la segunda apertura.
int validar_parametros(int argc, char *argv[], FILE **fp_catalogo, FILE **fp_datos);

#endif
