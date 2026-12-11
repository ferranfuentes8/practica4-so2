/*
 * Interfaz para validar e imprimir las estadísticas acumuladas por sensor.
 */
#ifndef IMPRESION_RESULTADO_H
#define IMPRESION_RESULTADO_H

#include <stdbool.h>
#include "catalogo.h"

// Valida la invariante de conteo de cada sensor (lineas * 24 == presentes + ausentes)
// e imprime la tabla TSV ordenada por ID ascendente por stdout.
// Devuelve true si la validación es correcta, o false si detecta inconsistencia.
bool imprimir_resultados(const SensorStats *catalogo, int k);

#endif
