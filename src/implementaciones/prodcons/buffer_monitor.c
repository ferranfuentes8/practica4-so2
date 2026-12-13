#include "buffer_monitor.h"
#include "csv_functions.h"
#include <stdlib.h>

bool cell_init(cell *c, size_t n) {
    c->nelems = 0;
    c->linea_inicial = 0;
    c->lines = calloc(n, sizeof(char *));
    if (c->lines == NULL) {
        return false;
    }

    // Reserva cada una de las N líneas de tamaño fijo MAX_LINEA (512 bytes).
    for (size_t i = 0; i < n; i++) {
        c->lines[i] = malloc(MAX_LINEA);
        if (c->lines[i] == NULL) {
            for (size_t j = 0; j < i; j++) {
                free(c->lines[j]);
            }
            free(c->lines);
            c->lines = NULL;
            return false;
        }
    }
    return true;
}

void cell_destroy(cell *c, size_t n) {
    if (c == NULL || c->lines == NULL) {
        return;
    }
    for (size_t i = 0; i < n; i++) {
        free(c->lines[i]);
    }
    free(c->lines);
    c->lines = NULL;
    c->nelems = 0;
    c->linea_inicial = 0;
}

bool monitor_init(BufferMonitor *m, size_t capacity, size_t block_size) {
    m->slots = calloc(capacity, sizeof(cell));
    if (m->slots == NULL) {
        return false;
    }

    // Pre-reserva los B bloques internos del búfer circular.
    for (size_t i = 0; i < capacity; i++) {
        if (!cell_init(&m->slots[i], block_size)) {
            for (size_t j = 0; j < i; j++) {
                cell_destroy(&m->slots[j], block_size);
            }
            free(m->slots);
            m->slots = NULL;
            return false;
        }
    }

    m->capacity = capacity;
    m->block_size = block_size;
    m->in = 0;
    m->out = 0;
    m->count = 0;
    m->closed = false;

    pthread_mutex_init(&m->mutex, NULL);
    pthread_cond_init(&m->not_full, NULL);
    pthread_cond_init(&m->not_empty, NULL);
    return true;
}

void monitor_put(BufferMonitor *m, cell *prod_cell) {
    pthread_mutex_lock(&m->mutex);

    // Espera pasiva en bucle while mientras el búfer esté completamente lleno.
    while (m->count == m->capacity) {
        pthread_cond_wait(&m->not_full, &m->mutex);
    }

    // Intercambio de punteros (O(1)): deposita el bloque lleno del productor
    // en slots[in] y entrega al productor el bloque vacío que había en esa ranura.
    cell tmp = m->slots[m->in];
    m->slots[m->in] = *prod_cell;
    *prod_cell = tmp;

    m->in = (m->in + 1) % m->capacity;
    m->count++;

    // Se ha insertado un único bloque: basta despertar a un consumidor (signal).
    pthread_cond_signal(&m->not_empty);
    pthread_mutex_unlock(&m->mutex);
}

bool monitor_get(BufferMonitor *m, cell *cons_cell) {
    pthread_mutex_lock(&m->mutex);

    // Espera pasiva mientras no haya bloques disponibles y el productor siga activo.
    while (m->count == 0 && !m->closed) {
        pthread_cond_wait(&m->not_empty, &m->mutex);
    }

    // Si el búfer está vacío y cerrado, todos los bloques han sido consumidos.
    if (m->count == 0 && m->closed) {
        pthread_mutex_unlock(&m->mutex);
        return false;
    }

    // Intercambio de punteros (O(1)): el consumidor recibe el bloque pendiente
    // en exclusiva y devuelve su bloque ya procesado al búfer para reutilizarlo.
    cell tmp = m->slots[m->out];
    m->slots[m->out] = *cons_cell;
    *cons_cell = tmp;

    m->out = (m->out + 1) % m->capacity;
    m->count--;

    // Se ha liberado una ranura: despierta al único productor si estaba esperando.
    pthread_cond_signal(&m->not_full);
    pthread_mutex_unlock(&m->mutex);
    return true;
}

void monitor_close(BufferMonitor *m) {
    pthread_mutex_lock(&m->mutex);
    m->closed = true;
    // Se utiliza broadcast en lugar de signal porque puede haber múltiples
    // consumidores dormidos en not_empty que deben despertar para finalizar.
    pthread_cond_broadcast(&m->not_empty);
    pthread_mutex_unlock(&m->mutex);
}

void monitor_destroy(BufferMonitor *m) {
    if (m->slots != NULL) {
        for (size_t i = 0; i < m->capacity; i++) {
            cell_destroy(&m->slots[i], m->block_size);
        }
        free(m->slots);
        m->slots = NULL;
    }
    pthread_mutex_destroy(&m->mutex);
    pthread_cond_destroy(&m->not_full);
    pthread_cond_destroy(&m->not_empty);
}
