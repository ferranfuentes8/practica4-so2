#include "prodcons_workers.h"
#include "buffer_monitor.h"
#include "fichero_datos.h"
#include "procesamiento_fila.h"
#include <stdlib.h>
#include <pthread.h>

// Argumentos compartidos pasados a cada hilo consumidor en pthread_create.
typedef struct {
    BufferMonitor *monitor;         // Puntero al monitor del búfer circular.
    SensorStats *catalogo;          // Array compartido de estadísticas por sensor.
    int k;                          // Número total de sensores del catálogo.
    const char *nombre_fichero;     // Nombre del CSV.
    size_t tam_bloque;              // Tamaño N de filas por bloque.
    pthread_mutex_t *mutex_stats;   // Mutex que protege 'catalogo' y 'error_global'.
    bool *error_global;             // Bandera compartida para abortar limpiamente si hay error.
} ContextoConsumidor;

// Consulta thread-safe del estado de error global.
static bool hay_error(ContextoConsumidor *ctx) {
    pthread_mutex_lock(ctx->mutex_stats);
    bool err = *(ctx->error_global);
    pthread_mutex_unlock(ctx->mutex_stats);
    return err;
}

// Activa la bandera de error global de forma thread-safe.
static void marcar_error(ContextoConsumidor *ctx) {
    pthread_mutex_lock(ctx->mutex_stats);
    *(ctx->error_global) = true;
    pthread_mutex_unlock(ctx->mutex_stats);
}

// Función ejecutada por cada uno de los H hilos consumidores.
static void *rutina_consumidor(void *arg) {
    ContextoConsumidor *ctx = (ContextoConsumidor *)arg;

    // Cada consumidor posee su propio bloque privado en heap durante toda su vida.
    cell bloque_privado;
    if (!cell_init(&bloque_privado, ctx->tam_bloque)) {
        fprintf(stderr, "Error: Sin memoria para el bloque privado del consumidor.\n");
        marcar_error(ctx);
        return NULL;
    }

    // Extrae bloques del monitor hasta que esté cerrado y vacío.
    while (monitor_get(ctx->monitor, &bloque_privado)) {
        // Si otro hilo ya detectó un error, seguimos vaciando el búfer sin procesar
        // para no bloquear al productor ni cancelar hilos.
        if (hay_error(ctx)) {
            continue;
        }

        // Procesa todas las filas del bloque poseído en exclusiva.
        for (size_t i = 0; i < bloque_privado.nelems; i++) {
            FilaAnalizada fila;
            long num_linea_actual = bloque_privado.linea_inicial + (long)i;

            // El análisis sintáctico y conversión numérica ocurre fuera de todo mutex.
            if (!analizar_fila_datos(bloque_privado.lines[i],
                                     ctx->nombre_fichero,
                                     num_linea_actual, ctx->k, &fila)) {
                marcar_error(ctx);
                break;
            }

            // Sección crítica mínima: actualiza el sensor correspondiente en el catálogo.
            pthread_mutex_lock(ctx->mutex_stats);
            aplicar_fila_analizada(ctx->catalogo, &fila);
            pthread_mutex_unlock(ctx->mutex_stats);
        }
    }

    // Libera el bloque privado antes de finalizar el hilo.
    cell_destroy(&bloque_privado, ctx->tam_bloque);
    return NULL;
}

bool procesar_fichero_datos_prodcons(FILE *fp, const char *nombre_fichero,
                                     SensorStats *catalogo, int k,
                                     int num_consumidores,
                                     size_t tam_bloque,
                                     size_t cap_buffer) {
    // 1. Validar la cabecera del fichero de datos antes de lanzar hilos.
    if (!validar_cabecera_datos(fp, nombre_fichero)) {
        return false;
    }

    // 2. Inicializar el monitor del búfer circular (reserva B bloques).
    BufferMonitor monitor;
    if (!monitor_init(&monitor, cap_buffer, tam_bloque)) {
        fprintf(stderr, "Error: No se pudo inicializar el monitor del búfer.\n");
        return false;
    }

    // 3. Reservar el bloque privado del hilo principal (productor).
    cell bloque_productor;
    if (!cell_init(&bloque_productor, tam_bloque)) {
        fprintf(stderr, "Error: No se pudo reservar el bloque privado del productor.\n");
        monitor_destroy(&monitor);
        return false;
    }

    pthread_mutex_t mutex_stats = PTHREAD_MUTEX_INITIALIZER;
    bool error_global = false;

    ContextoConsumidor ctx = {
        .monitor = &monitor,
        .catalogo = catalogo,
        .k = k,
        .nombre_fichero = nombre_fichero,
        .tam_bloque = tam_bloque,
        .mutex_stats = &mutex_stats,
        .error_global = &error_global
    };

    // 4. Crear los H hilos consumidores.
    pthread_t *hilos = malloc((size_t)num_consumidores * sizeof(pthread_t));
    if (hilos == NULL) {
        fprintf(stderr, "Error: Sin memoria para los identificadores de hilos.\n");
        cell_destroy(&bloque_productor, tam_bloque);
        monitor_destroy(&monitor);
        pthread_mutex_destroy(&mutex_stats);
        return false;
    }

    int creados = 0;
    for (int i = 0; i < num_consumidores; i++) {
        if (pthread_create(&hilos[i], NULL, rutina_consumidor, &ctx) != 0) {
            fprintf(stderr, "Error: No se pudo crear el hilo consumidor %d.\n", i);
            marcar_error(&ctx);
            break;
        }
        creados++;
    }

    // 5. Bucle del productor (hilo principal): lee el CSV en bloques de hasta N filas.
    long num_linea = 1; // La línea 1 fue la cabecera.
    bool fin_fichero = false;

    while (!fin_fichero && !hay_error(&ctx)) {
        bloque_productor.nelems = 0;
        bloque_productor.linea_inicial = num_linea + 1;

        while (bloque_productor.nelems < tam_bloque) {
            EstadoLecturaDatos estado = leer_linea_datos(
                fp, nombre_fichero, num_linea + 1,
                bloque_productor.lines[bloque_productor.nelems]);

            if (estado == LECTURA_FIN) {
                fin_fichero = true;
                break;
            }
            if (estado == LECTURA_ERROR) {
                marcar_error(&ctx);
                fin_fichero = true;
                break;
            }

            num_linea++;
            bloque_productor.nelems++;
        }

        // Si se leyó al menos 1 fila, inserta el bloque e intercambia por uno vacío.
        if (bloque_productor.nelems > 0) {
            monitor_put(&monitor, &bloque_productor);
        }
    }

    // 6. Cierre ordenado: notifica a los consumidores y espera a que vacíen el búfer.
    monitor_close(&monitor);

    for (int i = 0; i < creados; i++) {
        pthread_join(hilos[i], NULL);
    }

    // 7. Liberación limpia de todos los recursos dinámicos y primitivas POSIX.
    free(hilos);
    cell_destroy(&bloque_productor, tam_bloque);
    monitor_destroy(&monitor);
    pthread_mutex_destroy(&mutex_stats);

    return !error_global;
}
