#ifndef FICHERO_DATOS_H
#define FICHERO_DATOS_H

#include <stdio.h>
#include <stdbool.h>
#include "catalogo.h"

// Lee el fichero de medidas línea a línea en una sola pasada, valida su formato
// y actualiza las estadísticas (mínimos, máximos, presentes y ausentes) en el catálogo.
// Devuelve true si todo el fichero se procesó sin errores, o false si hubo algún fallo.
bool procesar_fichero_datos(FILE *fp, const char *nombre_fichero, SensorStats *catalogo, int k);

#endif
