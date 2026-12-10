#ifndef CATALOGO_H
#define CATALOGO_H

#include <stdio.h>

// Estructura que representa cada sensor del catálogo (ID de 0 a K-1)
// y almacena sus estadísticas acumuladas durante la lectura de datos.
typedef struct {
    int id;
    char *codi_eoi;
    char *magnitud;
    char *unidad;

    long lineas;         // Número de filas de este ID en el fichero de datos
    long presentes;      // Medidas no vacías (incluye 0 y negativos)
    long ausentes;       // Medidas vacías

    double min_val;
    char fecha_min[16];  // Formato AAAA-MM-DD + '\0'
    int hora_min;        // De 1 a 24

    double max_val;
    char fecha_max[16];
    int hora_max;
} SensorStats;

// Lee catalogo.csv, valida su formato y carga los K registros en RAM.
SensorStats *cargar_catalogo(FILE *fp, const char *nombre_fichero, int *out_k);

// Libera toda la memoria dinámica reservada para el catálogo
void liberar_catalogo(SensorStats *catalogo, int k);

#endif
