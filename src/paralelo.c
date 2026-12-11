/*
 * Punto de entrada paralelo. Prepara el catálogo y el flujo de medidas,
 * crea H trabajadores con buffers privados de N filas, los espera y publica
 * resultados solo si todas las filas pudieron procesarse.
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "catalogo.h"
#include "fichero_datos.h"
#include "impresion_resultado.h"
#include "implementaciones/paralelo/estado_paralelo.h"
#include "implementaciones/paralelo/params_paralelo.h"
#include "implementaciones/paralelo/paralelo_workers.h"

int main(int argc, char *argv[]) {
    int hilos = 0;
    int filas_por_bloque = 0;
    // Fase 1: validar H y N antes de abrir los ficheros o reservar memoria.
    if (!validar_parametros_paralelo(argc, argv, &hilos, &filas_por_bloque)) {
        return EXIT_FAILURE;
    }

    // Fase 2: cargar el catálogo; todavía no hay trabajadores concurrentes.
    FILE *fp_catalogo = fopen(argv[1], "r");
    if (fp_catalogo == NULL) {
        fprintf(stderr, "Error al abrir el catálogo '%s': %s.\n",
                argv[1], strerror(errno));
        return EXIT_FAILURE;
    }

    int cantidad_sensores = 0;
    SensorStats *catalogo = cargar_catalogo(fp_catalogo, argv[1], &cantidad_sensores);
    bool catalogo_cerrado = fclose(fp_catalogo) == 0;
    if (!catalogo_cerrado) {
        fprintf(stderr, "Error al cerrar el catálogo '%s'.\n", argv[1]);
    }
    if (catalogo == NULL || !catalogo_cerrado) {
        if (catalogo != NULL) {
            liberar_catalogo(catalogo, cantidad_sensores);
        }
        return EXIT_FAILURE;
    }

    // Fase 3: abrir medidas y consumir la cabecera antes de compartir el flujo.
    FILE *fp_datos = fopen(argv[2], "r");
    if (fp_datos == NULL) {
        fprintf(stderr, "Error al abrir el fichero de datos '%s': %s.\n",
                argv[2], strerror(errno));
        liberar_catalogo(catalogo, cantidad_sensores);
        return EXIT_FAILURE;
    }

    if (!validar_cabecera_datos(fp_datos, argv[2])) {
        liberar_catalogo(catalogo, cantidad_sensores);
        fclose(fp_datos);
        return EXIT_FAILURE;
    }

    // Fase 4: inicializar el estado compartido y preparar datos privados por hilo.
    EstadoParalelo estado;
    if (!inicializar_estado_paralelo(&estado, fp_datos, argv[2],
                                     catalogo, cantidad_sensores)) {
        liberar_catalogo(catalogo, cantidad_sensores);
        fclose(fp_datos);
        return EXIT_FAILURE;
    }

    pthread_t *ids_hilos = calloc((size_t)hilos, sizeof(*ids_hilos));
    ArgumentosTrabajador *argumentos = calloc((size_t)hilos, sizeof(*argumentos));
    if (ids_hilos == NULL || argumentos == NULL) {
        fprintf(stderr, "Error de memoria al reservar los trabajadores.\n");
        free(ids_hilos);
        free(argumentos);
        destruir_estado_paralelo(&estado);
        liberar_catalogo(catalogo, cantidad_sensores);
        fclose(fp_datos);
        return EXIT_FAILURE;
    }

    int preparados = 0;
    for (; preparados < hilos; preparados++) {
        argumentos[preparados].estado = &estado;
        argumentos[preparados].capacidad_bloque = filas_por_bloque;
        argumentos[preparados].bloque = malloc(
            (size_t)filas_por_bloque * sizeof(*argumentos[preparados].bloque));
        if (argumentos[preparados].bloque == NULL) {
            fprintf(stderr, "Error de memoria al reservar el bloque del trabajador %d.\n",
                    preparados + 1);
            break;
        }
    }

    if (preparados != hilos) {
        for (int i = 0; i < preparados; i++) {
            free(argumentos[i].bloque);
        }
        free(argumentos);
        free(ids_hilos);
        destruir_estado_paralelo(&estado);
        liberar_catalogo(catalogo, cantidad_sensores);
        fclose(fp_datos);
        return EXIT_FAILURE;
    }

    // Fase 5: crear H trabajadores; la lectura y los resultados se protegen por separado.
    int creados = 0;
    for (; creados < hilos; creados++) {
        int codigo = pthread_create(&ids_hilos[creados], NULL,
                                    trabajador_paralelo, &argumentos[creados]);
        if (codigo != 0) {
            fprintf(stderr, "Error al crear el hilo trabajador %d: %s.\n",
                    creados + 1, strerror(codigo));
            marcar_error_paralelo(&estado);
            break;
        }
    }

    // Fase 6: esperar a cada hilo; después del join ya no hay escritores concurrentes.
    bool correcto = creados == hilos;
    bool todos_terminaron = true;
    for (int i = 0; i < creados; i++) {
        void *resultado_hilo = NULL;
        int codigo = pthread_join(ids_hilos[i], &resultado_hilo);
        if (codigo != 0) {
            fprintf(stderr, "Error al esperar al hilo trabajador %d: %s.\n",
                    i + 1, strerror(codigo));
            correcto = false;
            todos_terminaron = false;
            continue;
        }
        if (resultado_hilo != NULL) {
            correcto = false;
        }
    }

    if (todos_terminaron) {
        bool hubo_error = false;
        if (!hay_error_paralelo(&estado, &hubo_error) || hubo_error) {
            correcto = false;
        }
    }

    // La impresión es secuencial y no necesita mutex porque todos los hilos ya terminaron.
    // No publicar resultados parciales si falló la lectura, el análisis o un hilo.
    if (!correcto) {
        fprintf(stderr, "El procesamiento paralelo no pudo completarse.\n");
    } else if (!imprimir_resultados(catalogo, cantidad_sensores)) {
        correcto = false;
    }

    // Los recursos compartidos solo se destruyen cuando todos los hilos están unidos.
    if (todos_terminaron) {
        if (!destruir_estado_paralelo(&estado)) {
            correcto = false;
        }
        for (int i = 0; i < hilos; i++) {
            free(argumentos[i].bloque);
        }
        free(argumentos);
        free(ids_hilos);
        liberar_catalogo(catalogo, cantidad_sensores);
        if (fclose(fp_datos) != 0) {
            fprintf(stderr, "Error al cerrar el fichero de datos '%s'.\n", argv[2]);
            correcto = false;
        }
    }

    return correcto ? EXIT_SUCCESS : EXIT_FAILURE;
}
