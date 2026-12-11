/*
 * Define los datos privados que recibe cada hilo y su función de entrada POSIX.
 */
#ifndef PARALELO_WORKERS_H
#define PARALELO_WORKERS_H

#include "estado_paralelo.h"

typedef struct {
    // estado es compartido; bloque y capacidad_bloque pertenecen solo a este hilo.
    EstadoParalelo *estado;
    FilaDatosParalela *bloque;
    int capacidad_bloque;
} ArgumentosTrabajador;

// Devuelve NULL al acabar por EOF y el argumento del hilo si detecta un fallo.
void *trabajador_paralelo(void *argumento);

#endif
