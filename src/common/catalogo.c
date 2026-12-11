/*
 * Carga el catálogo de sensores en memoria, valida sus filas y administra
 * la memoria dinámica asociada a los metadatos de cada sensor.
 */
#include "catalogo.h"
#include "csv_functions.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define COLS_CATALOGO 6

// Consume y comprueba la cabecera fija de seis columnas del catálogo.
static bool validar_cabecera_catalogo(FILE *fp, const char *nombre_fichero) {
    char linea[MAX_LINEA];

    if (fgets(linea, sizeof(linea), fp) == NULL) {
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer la cabecera del catálogo '%s'.\n", nombre_fichero);
            return false;
        }
        fprintf(stderr, "Error en '%s': el fichero de catálogo está vacío.\n", nombre_fichero);
        return false;
    }
    if (ferror(fp)) {
        fprintf(stderr, "Error al leer la cabecera del catálogo '%s'.\n", nombre_fichero);
        return false;
    }
    
    if (strchr(linea, '\n') == NULL && !feof(fp)) {
        // El byte de avance distingue una última línea de 511 bytes de una más larga.
        int siguiente = fgetc(fp);
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer la cabecera del catálogo '%s'.\n", nombre_fichero);
            return false;
        }
        if (siguiente != EOF) {
            fprintf(stderr, "Error en '%s' (línea 1): la cabecera supera los 511 bytes.\n",
                    nombre_fichero);
            return false;
        }
    }

    limpiar_salto_linea(linea);

    char *campos[COLS_CATALOGO];
    if (separar_columnas_csv(linea, campos, COLS_CATALOGO) != COLS_CATALOGO) {
        fprintf(stderr, "Error en '%s' (línea 1): cabecera inválida (se esperaban %d columnas).\n",
                nombre_fichero, COLS_CATALOGO);
        return false;
    }

    if (strcmp(campos[0], "ID") != 0 ||
        strcmp(campos[1], "CODI_EOI") != 0 ||
        strcmp(campos[2], "ESTACION") != 0 ||
        strcmp(campos[3], "MAGNITUD") != 0 ||
        strcmp(campos[4], "CONTAMINANTE") != 0 ||
        strcmp(campos[5], "UNIDAD") != 0) {
        fprintf(stderr, "Error en '%s' (línea 1): nombres de columna de cabecera incorrectos.\n",
                nombre_fichero);
        return false;
    }

    return true;
}

// Valida una fila, comprueba el ID consecutivo y copia los campos que conserva el catálogo.
// La última fila puede acabar en EOF sin '\n'; las filas intermedias deben estar completas.
static bool procesar_linea_catalogo(char *linea, bool tiene_salto, bool es_eof,
                                    const char *nombre_fichero, long num_linea,
                                    int id_esperado, SensorStats *sensor_destino) {
    if (!tiene_salto && !es_eof) {
        fprintf(stderr, "Error en '%s' (línea %ld): la línea supera los 511 bytes.\n",
                nombre_fichero, num_linea);
        return false;
    }

    limpiar_salto_linea(linea);

    char *campos[COLS_CATALOGO];
    if (separar_columnas_csv(linea, campos, COLS_CATALOGO) != COLS_CATALOGO) {
        fprintf(stderr, "Error en '%s' (línea %ld): número de columnas incorrecto (se esperaban %d).\n",
                nombre_fichero, num_linea, COLS_CATALOGO);
        return false;
    }

    int id;
    if (!parsear_entero_estricto(campos[0], &id) || id != id_esperado) {
        fprintf(stderr, "Error en '%s' (línea %ld): ID inválido o no consecutivo (se esperaba %d).\n",
                nombre_fichero, num_linea, id_esperado);
        return false;
    }

    if (campos[1][0] == '\0' || campos[3][0] == '\0' || campos[5][0] == '\0') {
        fprintf(stderr, "Error en '%s' (línea %ld): campos obligatorios vacíos en el catálogo.\n",
                nombre_fichero, num_linea);
        return false;
    }

    sensor_destino->id = id;
    sensor_destino->codi_eoi = strdup(campos[1]);
    sensor_destino->magnitud = strdup(campos[3]);
    sensor_destino->unidad = strdup(campos[5]);

    if (!sensor_destino->codi_eoi || !sensor_destino->magnitud || !sensor_destino->unidad) {
        fprintf(stderr, "Error de memoria duplicando textos del catálogo en línea %ld.\n", num_linea);
        return false;
    }

    return true;
}

// Libera tanto las cadenas de las entradas como el array completo.
void liberar_catalogo(SensorStats *catalogo, int k) {
    if (catalogo == NULL) return;
    // Los tres textos de cada sensor se reservaron individualmente al cargar el catálogo.
    for (int i = 0; i < k; i++) {
        free(catalogo[i].codi_eoi);
        free(catalogo[i].magnitud);
        free(catalogo[i].unidad);
    }
    free(catalogo);
}

// Carga filas con IDs 0..K-1 y devuelve la cantidad de sensores mediante out_k.
SensorStats *cargar_catalogo(FILE *fp, const char *nombre_fichero, int *out_k) {
    if (!validar_cabecera_catalogo(fp, nombre_fichero)) {
        return NULL;
    }

    // El array crece por duplicación para no tener que conocer K de antemano.
    int capacidad = 64;
    int count = 0;
    SensorStats *catalogo = calloc(capacidad, sizeof(SensorStats));
    if (catalogo == NULL) {
        fprintf(stderr, "Error de memoria al reservar el array del catálogo.\n");
        return NULL;
    }

    char linea[MAX_LINEA];
    long num_linea = 1;

    while (fgets(linea, sizeof(linea), fp) != NULL) {
        num_linea++;
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer el fichero de catálogo '%s' (línea %ld).\n",
                    nombre_fichero, num_linea);
            liberar_catalogo(catalogo, count);
            return NULL;
        }

        bool tiene_salto = (strchr(linea, '\n') != NULL);
        bool es_eof = (feof(fp) != 0);
        if (!tiene_salto && !es_eof) {
            // Una última línea de 511 bytes puede no haber activado aún el indicador EOF.
            int siguiente = fgetc(fp);
            if (ferror(fp)) {
                fprintf(stderr, "Error al leer el fichero de catálogo '%s' (línea %ld).\n",
                        nombre_fichero, num_linea);
                liberar_catalogo(catalogo, count);
                return NULL;
            }
            es_eof = (siguiente == EOF);
        }

        if (count >= capacidad) {
            int nueva_cap = capacidad * 2;
            SensorStats *tmp = realloc(catalogo, nueva_cap * sizeof(SensorStats));
            if (tmp == NULL) {
                fprintf(stderr, "Error de memoria al ampliar el array del catálogo.\n");
                liberar_catalogo(catalogo, count);
                return NULL;
            }
            // Inicializa las entradas nuevas para poder liberar con seguridad una carga parcial.
            memset(tmp + capacidad, 0, (nueva_cap - capacidad) * sizeof(SensorStats));
            catalogo = tmp;
            capacidad = nueva_cap;
        }

        if (!procesar_linea_catalogo(linea, tiene_salto, es_eof, nombre_fichero,
                                     num_linea, count, &catalogo[count])) {
            liberar_catalogo(catalogo, count + 1);
            return NULL;
        }

        count++;
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error al leer el fichero de catálogo '%s' (línea %ld).\n",
                nombre_fichero, num_linea + 1);
        liberar_catalogo(catalogo, count);
        return NULL;
    }

    *out_k = count;
    return catalogo;
}
