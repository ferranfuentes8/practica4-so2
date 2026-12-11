/*
 * Define las estadísticas acumuladas por sensor y la interfaz para cargar,
 * consultar y liberar el catálogo residente en memoria.
 */
#ifndef CATALOGO_H
#define CATALOGO_H

#include <stdio.h>

// Estructura que representa cada sensor del catálogo (ID de 0 a K-1)
// y almacena sus estadísticas acumuladas durante la lectura de datos.
typedef struct {
    int id;                 // Identificador consecutivo, usado como índice del array.
    char *codi_eoi;         // Metadatos de texto propios de la entrada, reservados en heap.
    char *magnitud;
    char *unidad;

    long lineas;         // Número de filas de este ID en el fichero de datos
    long presentes;      // Medidas no vacías (incluye 0 y negativos)
    long ausentes;       // Medidas vacías

    double min_val;        // Mínimo global entre las medidas presentes.
    char fecha_min[16];    // Fecha del mínimo, formato AAAA-MM-DD.
    int hora_min;          // Hora del mínimo, de 1 a 24.

    double max_val;        // Máximo global entre las medidas presentes.
    char fecha_max[16];    // Fecha del máximo, formato AAAA-MM-DD.
    int hora_max;          // Hora del máximo, de 1 a 24.
} SensorStats;

// Lee y valida el catálogo; devuelve un array indexado por ID o NULL si hay error.
// En éxito, escribe el número de entradas en out_k; el llamador debe liberar el array.
SensorStats *cargar_catalogo(FILE *fp, const char *nombre_fichero, int *out_k);

// Libera las cadenas de cada entrada y el array devuelto por cargar_catalogo.
void liberar_catalogo(SensorStats *catalogo, int k);

#endif
