#ifndef PROCESAMIENTO_FILA_H
#define PROCESAMIENTO_FILA_H

#include <stdbool.h>
#include "catalogo.h"

// Resumen privado de una fila diaria, listo para acumularse en las estadísticas.
typedef struct {
    int id;
    char fecha[11];
    long presentes;
    long ausentes;
    bool tiene_extremos;
    double min_val;
    int hora_min;
    double max_val;
    int hora_max;
} FilaAnalizada;

// Analiza una línea privada y la modifica al separar sus campos CSV.
bool analizar_fila_datos(char *linea, const char *nombre_fichero,
                         long num_linea, int k, FilaAnalizada *resultado);

// Acumula una fila ya validada; quien comparta el catálogo debe proteger esta llamada.
void aplicar_fila_analizada(SensorStats *catalogo, const FilaAnalizada *fila);

#endif
