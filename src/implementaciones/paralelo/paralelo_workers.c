/*
 * Implementa el bucle de cada trabajador: obtiene bloques, analiza sus filas
 * en memoria privada y delega la acumulación protegida al estado compartido.
 */
#include "paralelo_workers.h"
#include "procesamiento_fila.h"

void *trabajador_paralelo(void *argumento) {
    ArgumentosTrabajador *trabajador = argumento;

    // Repite la secuencia del enunciado: tomar bloque, analizar en privado y acumular.
    while (true) {
        int filas_leidas = 0;
        if (!leer_bloque_paralelo(trabajador->estado, trabajador->bloque,
                                  trabajador->capacidad_bloque, &filas_leidas)) {
            return trabajador;
        }
        if (filas_leidas == 0) {
            return NULL;
        }

        for (int i = 0; i < filas_leidas; i++) {
            FilaAnalizada fila;
            // Aquí no se mantiene ningún mutex: texto y resumen son privados del trabajador.
            if (!analizar_fila_datos(trabajador->bloque[i].texto,
                                     trabajador->estado->nombre_fichero,
                                     trabajador->bloque[i].numero_linea,
                                     trabajador->estado->cantidad_sensores, &fila)) {
                marcar_error_paralelo(trabajador->estado);
                return trabajador;
            }

            // Esta operación adquiere y libera mutex_resultados internamente.
            if (!acumular_fila_paralela(trabajador->estado, &fila)) {
                return trabajador;
            }
        }
    }
}
