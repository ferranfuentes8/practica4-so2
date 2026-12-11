/*
 * Orquesta el recorrido secuencial del fichero de medidas usando el lector
 * y el analizador compartidos; las estadísticas se actualizan fila a fila.
 */
#include "fichero_datos_secuencial.h"
#include "fichero_datos.h"
#include "procesamiento_fila.h"

bool procesar_fichero_datos_secuencial(FILE *fp, const char *nombre_fichero,
                                       SensorStats *catalogo, int k) {
    if (!validar_cabecera_datos(fp, nombre_fichero)) {
        return false;
    }

    char linea[MAX_LINEA];
    long num_linea = 1;

    // Cada fila se lee, analiza y aplica antes de avanzar a la siguiente.
    while (true) {
        EstadoLecturaDatos estado = leer_linea_datos(
            fp, nombre_fichero, num_linea + 1, linea);
        if (estado == LECTURA_FIN) {
            return true;
        }
        if (estado == LECTURA_ERROR) {
            return false;
        }

        num_linea++;
        FilaAnalizada fila;
        if (!analizar_fila_datos(linea, nombre_fichero, num_linea, k, &fila)) {
            return false;
        }
        aplicar_fila_analizada(catalogo, &fila);
    }
}
