/*
 * Comprueba los argumentos específicos de paralelo y valida que H y N
 * puedan usarse para reservar las estructuras de trabajadores y bloques.
 */
#include "params_paralelo.h"
#include "estado_paralelo.h"
#include "paralelo_workers.h"
#include "csv_functions.h"
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

// Usa el conversor decimal compartido y rechaza cero y valores negativos.
static bool convertir_positivo(const char *texto, const char *nombre,
                               int *resultado) {
    if (!parsear_entero_estricto(texto, resultado) || *resultado <= 0) {
        fprintf(stderr, "Error: %s debe ser un entero positivo.\n", nombre);
        return false;
    }
    return true;
}

bool validar_parametros_paralelo(int argc, char *argv[], int *hilos,
                                 int *filas_por_bloque) {
    if (argc != 5) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <datos.csv> <H> <N>\n", argv[0]);
        return false;
    }

    if (!convertir_positivo(argv[3], "H", hilos) ||
        !convertir_positivo(argv[4], "N", filas_por_bloque)) {
        return false;
    }

    // Comprueba las multiplicaciones usadas al reservar arrays por hilo y por bloque.
    if ((size_t)*filas_por_bloque > SIZE_MAX / sizeof(FilaDatosParalela) ||
        (size_t)*hilos > SIZE_MAX / sizeof(pthread_t) ||
        (size_t)*hilos > SIZE_MAX / sizeof(ArgumentosTrabajador)) {
        fprintf(stderr, "Error: H o N es demasiado grande.\n");
        return false;
    }

    return true;
}
