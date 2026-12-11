/*
 * Estado compartido y operaciones sincronizadas de paralelo. Los trabajadores
 * usan estas funciones para reservar bloques y acumular resultados sin manejar
 * directamente los mutex ni el estado mutable protegido.
 * El flujo normal es lectura (mutex_lectura), análisis privado sin mutex y
 * acumulación (mutex_resultados); nunca se mantienen los dos mutex a la vez.
 */
#ifndef ESTADO_PARALELO_H
#define ESTADO_PARALELO_H

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include "catalogo.h"
#include "csv_functions.h"
#include "procesamiento_fila.h"

typedef struct {
    // Cada trabajador tiene su propio buffer; numero_linea conserva el diagnóstico original.
    char texto[MAX_LINEA];
    long numero_linea;
} FilaDatosParalela;

// Agrupa el flujo y el catálogo compartidos con el mutex que protege cada recurso.
typedef struct {
    // La configuración no cambia tras crear los trabajadores.
    FILE *fichero;
    const char *nombre_fichero;
    long ultima_linea;  // Protegido por mutex_lectura
    bool fin_lectura;   // Protegido por mutex_lectura
    bool error;         // Protegido por mutex_lectura
    pthread_mutex_t mutex_lectura;

    SensorStats *catalogo;       // Escrituras protegidas por mutex_resultados
    int cantidad_sensores;       // Configuración inmutable durante el procesamiento
    pthread_mutex_t mutex_resultados;
} EstadoParalelo;

// Inicializa el estado y sus dos mutex después de validar la cabecera.
// No toma propiedad de fichero ni catálogo: siguen perteneciendo al hilo principal.
bool inicializar_estado_paralelo(EstadoParalelo *estado, FILE *fichero,
                                 const char *nombre_fichero,
                                 SensorStats *catalogo, int cantidad_sensores);

// Lee hasta capacidad filas consecutivas y devuelve su cantidad en filas_leidas.
// Devuelve false ante error de lectura o mutex; un bloque vacío indica EOF o fallo ya señalado.
bool leer_bloque_paralelo(EstadoParalelo *estado, FilaDatosParalela *bloque,
                          int capacidad, int *filas_leidas);

// Acumula un resumen ya analizado bajo el mutex de resultados.
// Devuelve false si falla la operación de mutex.
bool acumular_fila_paralela(EstadoParalelo *estado, const FilaAnalizada *fila);

// Detiene la asignación de nuevos bloques después de un error de análisis.
// Devuelve false si no se pudo adquirir o liberar el mutex de lectura.
bool marcar_error_paralelo(EstadoParalelo *estado);

// Consulta el estado de error bajo el mutex de lectura.
bool hay_error_paralelo(EstadoParalelo *estado, bool *hay_error);

// Destruye los mutex después de que todos los trabajadores hayan terminado.
// Devuelve false si pthread_mutex_destroy informa un error.
bool destruir_estado_paralelo(EstadoParalelo *estado);

#endif
