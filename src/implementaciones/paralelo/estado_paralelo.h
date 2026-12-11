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

// Inicializa los dos mutex después de que el hilo principal haya validado la cabecera.
bool inicializar_estado_paralelo(EstadoParalelo *estado, FILE *fichero,
                                 const char *nombre_fichero,
                                 SensorStats *catalogo, int cantidad_sensores);

// Lee hasta capacidad filas consecutivas bajo el mutex de lectura.
bool leer_bloque_paralelo(EstadoParalelo *estado, FilaDatosParalela *bloque,
                          int capacidad, int *filas_leidas);

// Analiza una fila fuera de los mutex y acumula su resumen bajo el mutex de resultados.
bool acumular_fila_paralela(EstadoParalelo *estado, const FilaAnalizada *fila);

// Detiene la asignación de nuevos bloques después de un error de análisis.
bool marcar_error_paralelo(EstadoParalelo *estado);

// Consulta el estado de error bajo el mutex de lectura.
bool hay_error_paralelo(EstadoParalelo *estado, bool *hay_error);

// Destruye los mutex después de que todos los trabajadores hayan terminado.
bool destruir_estado_paralelo(EstadoParalelo *estado);

#endif
