/*
 * Comprueba que los resúmenes diarios se combinan sin depender del orden
 * de llegada y que una fila enteramente ausente no inventa extremos.
 */
#include "../common/catalogo.h"
#include "../common/csv_functions.h"
#include "../common/procesamiento_fila.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Genera una fila diaria, la analiza y combina su resumen con las estadísticas.
static void procesar_dia(SensorStats *sensor, const char *fecha,
                         const char *horas[24], long num_linea) {
    char linea[MAX_LINEA];
    int usados = snprintf(linea, sizeof(linea), "%d,%s", sensor->id, fecha);
    assert(usados > 0 && (size_t)usados < sizeof(linea));

    for (int i = 0; i < 24; i++) {
        int escritos = snprintf(linea + usados, sizeof(linea) - (size_t)usados,
                                ",%s", horas[i] == NULL ? "" : horas[i]);
        assert(escritos > 0 && (size_t)escritos < sizeof(linea) - (size_t)usados);
        usados += escritos;
    }

    FilaAnalizada fila;
    bool valido = analizar_fila_datos(linea, "datos.csv", num_linea,
                                      sensor->id + 1, &fila);
    assert(valido);
    if (!valido) {
        abort();
    }
    aplicar_fila_analizada(sensor, &fila);
}

// Compara contadores y extremos que deben ser independientes del orden de entrada.
static void comprobar_mismo_resultado(const SensorStats *a, const SensorStats *b) {
    assert(a->lineas == b->lineas);
    assert(a->presentes == b->presentes);
    assert(a->ausentes == b->ausentes);
    assert(a->min_val == b->min_val);
    assert(strcmp(a->fecha_min, b->fecha_min) == 0);
    assert(a->hora_min == b->hora_min);
    assert(a->max_val == b->max_val);
    assert(strcmp(a->fecha_max, b->fecha_max) == 0);
    assert(a->hora_max == b->hora_max);
}

int main(void) {
    // Las mismas dos fechas se acumulan en ambos órdenes y deben producir iguales extremos.
    const char *dia_29[24] = {"2", "5", "-1"};
    const char *dia_28[24] = {"5", "2"};
    SensorStats primero = {.id = 0};
    SensorStats inverso = {.id = 0};

    procesar_dia(&primero, "2024-02-29", dia_29, 2);
    procesar_dia(&primero, "2024-02-28", dia_28, 3);
    procesar_dia(&inverso, "2024-02-28", dia_28, 2);
    procesar_dia(&inverso, "2024-02-29", dia_29, 3);

    assert(primero.lineas == 2);
    assert(primero.presentes == 5);
    assert(primero.ausentes == 43);
    assert(primero.min_val == -1.0);
    assert(strcmp(primero.fecha_min, "2024-02-29") == 0);
    assert(primero.hora_min == 3);
    assert(primero.max_val == 5.0);
    assert(strcmp(primero.fecha_max, "2024-02-28") == 0);
    assert(primero.hora_max == 1);
    comprobar_mismo_resultado(&primero, &inverso);

    const char *sin_medidas[24] = {0};
    SensorStats ausente = {.id = 0};
    procesar_dia(&ausente, "2024-02-29", sin_medidas, 2);
    assert(ausente.lineas == 1);
    assert(ausente.presentes == 0);
    assert(ausente.ausentes == 24);
    assert(!ausente.fecha_min[0] && !ausente.fecha_max[0]);

    return 0;
}
