#ifndef FICHERO_DATOS_SECUENCIAL_H
#define FICHERO_DATOS_SECUENCIAL_H

#include <stdio.h>
#include <stdbool.h>
#include "catalogo.h"

// Recorre secuencialmente el fichero y aplica las filas analizadas al catálogo.
bool procesar_fichero_datos_secuencial(FILE *fp, const char *nombre_fichero,
                                       SensorStats *catalogo, int k);

#endif
