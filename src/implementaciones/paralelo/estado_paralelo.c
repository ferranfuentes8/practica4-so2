/*
 * Implementa las operaciones sobre recursos compartidos. Cada operación
 * adquiere y libera internamente su mutex para que los trabajadores no
 * manipulen directamente la posición del fichero ni el catálogo compartido.
 */
#include "estado_paralelo.h"
#include "fichero_datos.h"
#include "procesamiento_fila.h"
#include <string.h>

static bool informar_error_mutex(const char *operacion, int codigo) {
    fprintf(stderr, "Error al %s un mutex de paralelo: %s.\n",
            operacion, strerror(codigo));
    return false;
}

bool inicializar_estado_paralelo(EstadoParalelo *estado, FILE *fichero,
                                 const char *nombre_fichero,
                                 SensorStats *catalogo, int cantidad_sensores) {
    estado->fichero = fichero;
    estado->nombre_fichero = nombre_fichero;
    estado->ultima_linea = 1;
    estado->fin_lectura = false;
    estado->error = false;
    estado->catalogo = catalogo;
    estado->cantidad_sensores = cantidad_sensores;

    int codigo = pthread_mutex_init(&estado->mutex_lectura, NULL);
    if (codigo != 0) {
        return informar_error_mutex("inicializar", codigo);
    }

    codigo = pthread_mutex_init(&estado->mutex_resultados, NULL);
    if (codigo != 0) {
        informar_error_mutex("inicializar", codigo);
        codigo = pthread_mutex_destroy(&estado->mutex_lectura);
        if (codigo != 0) {
            informar_error_mutex("destruir", codigo);
        }
        return false;
    }

    return true;
}

bool leer_bloque_paralelo(EstadoParalelo *estado, FilaDatosParalela *bloque,
                          int capacidad, int *filas_leidas) {
    int codigo = pthread_mutex_lock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("bloquear", codigo);
    }

    // Se mantiene el mutex durante todas las lecturas para asignar bloques contiguos.
    // ultima_linea comienza en 1 porque la cabecera ya la consumió el hilo principal.
    bool correcto = true;
    *filas_leidas = 0;
    while (!estado->error && !estado->fin_lectura && *filas_leidas < capacidad) {
        long numero_linea = estado->ultima_linea + 1;
        EstadoLecturaDatos lectura = leer_linea_datos(
            estado->fichero, estado->nombre_fichero, numero_linea,
            bloque[*filas_leidas].texto);

        if (lectura == LECTURA_FIN) {
            // Conserva cualquier fila leída antes del EOF para que el bloque final sea parcial.
            estado->fin_lectura = true;
            break;
        }
        if (lectura == LECTURA_ERROR) {
            // El error impide asignar más bloques y descarta este bloque incompleto.
            estado->error = true;
            correcto = false;
            break;
        }

        estado->ultima_linea = numero_linea;
        bloque[*filas_leidas].numero_linea = numero_linea;
        (*filas_leidas)++;
    }

    codigo = pthread_mutex_unlock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("desbloquear", codigo);
    }
    return correcto;
}

bool acumular_fila_paralela(EstadoParalelo *estado, const FilaAnalizada *fila) {
    int codigo = pthread_mutex_lock(&estado->mutex_resultados);
    if (codigo != 0) {
        return informar_error_mutex("bloquear", codigo);
    }

    // La fila completa se combina en una sola sección crítica de resultados.
    aplicar_fila_analizada(estado->catalogo, fila);

    codigo = pthread_mutex_unlock(&estado->mutex_resultados);
    if (codigo != 0) {
        return informar_error_mutex("desbloquear", codigo);
    }
    return true;
}

bool marcar_error_paralelo(EstadoParalelo *estado) {
    int codigo = pthread_mutex_lock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("bloquear", codigo);
    }

    estado->error = true;

    codigo = pthread_mutex_unlock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("desbloquear", codigo);
    }
    return true;
}

bool hay_error_paralelo(EstadoParalelo *estado, bool *hay_error) {
    int codigo = pthread_mutex_lock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("bloquear", codigo);
    }

    *hay_error = estado->error;

    codigo = pthread_mutex_unlock(&estado->mutex_lectura);
    if (codigo != 0) {
        return informar_error_mutex("desbloquear", codigo);
    }
    return true;
}

bool destruir_estado_paralelo(EstadoParalelo *estado) {
    bool correcto = true;
    int codigo = pthread_mutex_destroy(&estado->mutex_resultados);
    if (codigo != 0) {
        correcto = informar_error_mutex("destruir", codigo);
    }

    codigo = pthread_mutex_destroy(&estado->mutex_lectura);
    if (codigo != 0) {
        informar_error_mutex("destruir", codigo);
        correcto = false;
    }
    return correcto;
}
