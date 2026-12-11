/*
 * Comprueba la consistencia de las estadísticas y escribe la tabla final
 * en TSV por la salida estándar.
 */
#include "impresion_resultado.h"
#include <stdio.h>

// Imprime la tabla TSV final por stdout siguiendo exactamente el formato del guion
// y verificando la invariante de conteo (lineas * 24 == presentes + ausentes) por sensor.
bool imprimir_resultados(const SensorStats *catalogo, int k) {
    // Imprimir la cabecera exacta separada por tabuladores (\t)
    printf("ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\tMAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n");

    // Recorrer el catálogo de 0 a K-1 (ya está ordenado por ID ascendente)
    for (int i = 0; i < k; i++) {
        const SensorStats *s = &catalogo[i];

        // Validar invariante: el total de posiciones horarias debe ser 24 por cada fila leída
        if (s->lineas * 24 != (s->presentes + s->ausentes)) {
            fprintf(stderr, "Error interno de consistencia en ID %d: lineas*24 (%ld) != presentes+ausentes (%ld).\n",
                    s->id, s->lineas * 24, s->presentes + s->ausentes);
            return false;
        }

        // Solo se imprimen los sensores que tengan al menos una fila en el fichero de datos
        if (s->lineas == 0) {
            continue;
        }

        // Si el sensor tiene filas pero todas sus medidas son vacías (presentes == 0), imprimir NA
        if (s->presentes == 0) {
            printf("%d\t%s\t%s\t%s\tNA\tNA\tNA\tNA\tNA\tNA\t0\t%ld\n",
                   s->id, s->codi_eoi, s->magnitud, s->unidad, s->ausentes);
        } else {
            // Formatear MIN y MAX con 3 decimales (%.3f) y las horas con 2 dígitos (%02d)
            printf("%d\t%s\t%s\t%s\t%.3f\t%s\t%02d\t%.3f\t%s\t%02d\t%ld\t%ld\n",
                   s->id, s->codi_eoi, s->magnitud, s->unidad,
                   s->min_val, s->fecha_min, s->hora_min,
                   s->max_val, s->fecha_max, s->hora_max,
                   s->presentes, s->ausentes);
        }
    }

    return true;
}
