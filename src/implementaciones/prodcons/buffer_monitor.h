#ifndef BUFFER_MONITOR_H
#define BUFFER_MONITOR_H

#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

// Representa un bloque de hasta N filas consecutivas del fichero de datos.
typedef struct {
    size_t nelems;       // Número de filas válidas almacenadas actualmente en el bloque (0..N).
    long linea_inicial;  // Número de línea en el CSV de la primera fila del bloque (para errores).
    char **lines;        // Array de N punteros a búferes de MAX_LINEA bytes reservados en heap.
} cell;

// Estado interno encapsulado del monitor: ningún otro módulo debe acceder
// directamente a sus campos ni a sus primitivas de sincronización.
typedef struct {
    cell *slots;              // Búfer circular de B bloques pre-reservados.
    size_t capacity;          // Capacidad máxima B del búfer circular (en bloques).
    size_t block_size;        // Número máximo N de filas por bloque.
    size_t in;                // Índice de inserción del productor (0..B-1).
    size_t out;               // Índice de extracción de los consumidores (0..B-1).
    size_t count;             // Número de bloques ocupados actualmente (0..B).
    bool closed;              // Indica que el productor ha alcanzado EOF y no habrá más bloques.
    pthread_mutex_t mutex;    // Garantiza exclusión mutua sobre el estado del monitor.
    pthread_cond_t not_full;  // Cola de espera pasiva para el productor cuando count == B.
    pthread_cond_t not_empty; // Cola de espera pasiva para consumidores cuando count == 0 && !closed.
} BufferMonitor;

// Reserva en heap un bloque privado de N líneas de MAX_LINEA bytes cada una.
bool cell_init(cell *c, size_t n);

// Libera las N cadenas y el array de punteros de un bloque.
void cell_destroy(cell *c, size_t n);

// Inicializa el monitor reservando B bloques en el búfer circular y las primitivas POSIX.
bool monitor_init(BufferMonitor *m, size_t capacity, size_t block_size);

// Inserta un bloque lleno en el búfer bloqueando pasivamente si está lleno.
// Intercambia el bloque lleno del productor por uno vacío del búfer.
void monitor_put(BufferMonitor *m, cell *prod_cell);

// Extrae un bloque lleno del búfer bloqueando pasivamente si está vacío y abierto.
// Intercambia el bloque procesado del consumidor por el nuevo bloque lleno.
// Devuelve false cuando el monitor está cerrado y vacío (fin de trabajo).
bool monitor_get(BufferMonitor *m, cell *cons_cell);

// Marca el monitor como cerrado y despierta mediante broadcast a todos los consumidores.
void monitor_close(BufferMonitor *m);

// Libera los B bloques internos del monitor y destruye el mutex y variables de condición.
void monitor_destroy(BufferMonitor *m);

#endif
