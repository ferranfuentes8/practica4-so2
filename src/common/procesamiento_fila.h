/*
 * Contrato entre el análisis privado de una fila y la acumulación de sus
 * estadísticas en el catálogo, compartido por las implementaciones.
 */
#ifndef PROCESAMIENTO_FILA_H
#define PROCESAMIENTO_FILA_H

#include <stdbool.h>
#include "catalogo.h"

// Resumen privado de una fila diaria, listo para acumularse en las estadísticas.
typedef struct {
    int id;                 // Índice del sensor en el catálogo.
    char fecha[11];         // Fecha validada AAAA-MM-DD y terminador nulo.
    long presentes;         // Número de valores horarios no vacíos en la fila.
    long ausentes;          // Número de valores horarios vacíos en la fila.
    bool tiene_extremos;    // False cuando las 24 medidas están ausentes.
    double min_val;         // Mínimo diario entre los valores presentes.
    int hora_min;           // Hora del mínimo, de 1 a 24.
    double max_val;         // Máximo diario entre los valores presentes.
    int hora_max;           // Hora del máximo, de 1 a 24.
} FilaAnalizada;

// Valida y analiza una línea privada, que se modifica al separar sus campos CSV.
// Solo escribe resultado si toda la fila es válida; devuelve false y muestra el error en caso contrario.
bool analizar_fila_datos(char *linea, const char *nombre_fichero,
                         long num_linea, int k, FilaAnalizada *resultado);

// Combina un resumen válido en el catálogo. El llamador protege la llamada si hay acceso concurrente.
void aplicar_fila_analizada(SensorStats *catalogo, const FilaAnalizada *fila);

#endif
