#ifndef PRODCONS_WORKERS_H
#define PRODCONS_WORKERS_H

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include "catalogo.h"

// Procesa el fichero de medidas mediante 1 productor (hilo actual) y H consumidores.
// Devuelve true si todo el fichero se procesó sin errores, o false en caso contrario.
bool procesar_fichero_datos_prodcons(FILE *fp, const char *nombre_fichero,
                                     SensorStats *catalogo, int k,
                                     int num_consumidores,
                                     size_t tam_bloque,
                                     size_t cap_buffer);

#endif
