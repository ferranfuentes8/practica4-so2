#include "fichero_datos.h"
#include "csv_functions.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define COLS_DATOS 26

// Función interna 1: Valida que la cabecera del fichero de datos no esté vacía,
// no supere los 511 bytes y tenga exactamente las 26 columnas (ID, FECHA, H01..H24).
static bool validar_cabecera_datos(FILE *fp, const char *nombre_fichero) {
    char linea[MAX_LINEA];

    // Comprobar que el fichero de datos no está vacío leyendo la línea 1
    if (fgets(linea, sizeof(linea), fp) == NULL) {
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer la cabecera del fichero de datos '%s'.\n",
                    nombre_fichero);
            return false;
        }
        fprintf(stderr, "Error en '%s': el fichero de datos está vacío.\n", nombre_fichero);
        return false;
    }
    if (ferror(fp)) {
        fprintf(stderr, "Error al leer la cabecera del fichero de datos '%s'.\n",
                nombre_fichero);
        return false;
    }

    // La cabecera debe caber en el búfer y terminar con '\n'.
    if (strchr(linea, '\n') == NULL) {
        if (!feof(fp)) {
            fprintf(stderr, "Error en '%s' (línea 1): la cabecera supera los 511 bytes.\n",
                    nombre_fichero);
        } else {
            fprintf(stderr, "Error en '%s' (línea 1): la cabecera no termina con '\\n'.\n",
                    nombre_fichero);
        }
        return false;
    }

    limpiar_salto_linea(linea);

    // Separar columnas y comprobar que hay exactamente 26
    char *campos[COLS_DATOS];
    if (separar_columnas_csv(linea, campos, COLS_DATOS) != COLS_DATOS) {
        fprintf(stderr, "Error en '%s' (línea 1): cabecera inválida (se esperaban %d columnas).\n",
                nombre_fichero, COLS_DATOS);
        return false;
    }

    // Validar las dos primeras columnas fijas: ID y FECHA
    if (strcmp(campos[0], "ID") != 0 || strcmp(campos[1], "FECHA") != 0) {
        fprintf(stderr, "Error en '%s' (línea 1): las primeras columnas deben ser ID y FECHA.\n",
                nombre_fichero);
        return false;
    }

    // Validar que las columnas 2 a 25 sean exactamente H01, H02, ..., H24
    char etiqueta_esperada[8];
    for (int h = 1; h <= 24; h++) {
        snprintf(etiqueta_esperada, sizeof(etiqueta_esperada), "H%02d", h);
        // Si la etiqueta de la columna no coincide con H01..H24, abortar
        if (strcmp(campos[h + 1], etiqueta_esperada) != 0) {
            fprintf(stderr, "Error en '%s' (línea 1): se esperaba columna '%s' y se encontró '%s'.\n",
                    nombre_fichero, etiqueta_esperada, campos[h + 1]);
            return false;
        }
    }
    
    return true;
}

// Función interna 2: Valida una fecha real con formato AAAA-MM-DD.
static bool validar_formato_fecha(const char *fecha) {
    if (strlen(fecha) != 10 || fecha[4] != '-' || fecha[7] != '-') {
        return false;
    }

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (fecha[i] < '0' || fecha[i] > '9') {
            return false;
        }
    }

    int anio = (fecha[0] - '0') * 1000 + (fecha[1] - '0') * 100 +
               (fecha[2] - '0') * 10 + (fecha[3] - '0');
    int mes = (fecha[5] - '0') * 10 + (fecha[6] - '0');
    int dia = (fecha[8] - '0') * 10 + (fecha[9] - '0');

    // El calendario gregoriano no tiene año cero.
    if (anio == 0 || mes < 1 || mes > 12) {
        return false;
    }

    static const int dias_por_mes[] = {31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31};
    int max_dias = dias_por_mes[mes - 1];
    // Los años de siglo solo son bisiestos si también son divisibles por 400.
    bool es_bisiesto = anio % 4 == 0 && (anio % 100 != 0 || anio % 400 == 0);
    if (mes == 2 && es_bisiesto) {
        max_dias++;
    }

    return dia >= 1 && dia <= max_dias;
}

// Función interna 3: Valida una línea de medidas completa y actualiza las
// estadísticas del sensor correspondiente en un único recorrido de 24 horas.
static bool procesar_linea_datos(char *linea, bool tiene_salto, bool es_eof,
                                 const char *nombre_fichero, long num_linea,
                                 SensorStats *catalogo, int k) {
    if (!tiene_salto) {
        if (!es_eof) {
            fprintf(stderr, "Error en '%s' (línea %ld): la línea supera los 511 bytes.\n",
                    nombre_fichero, num_linea);
        } else {
            fprintf(stderr, "Error en '%s' (línea %ld): la línea no termina con '\\n'.\n",
                    nombre_fichero, num_linea);
        }
        return false;
    }

    limpiar_salto_linea(linea);

    // Trocear las 26 columnas de la línea sin usar strtok
    char *campos[COLS_DATOS];
    if (separar_columnas_csv(linea, campos, COLS_DATOS) != COLS_DATOS) {
        fprintf(stderr, "Error en '%s' (línea %ld): número de columnas incorrecto (se esperaban %d).\n",
                nombre_fichero, num_linea, COLS_DATOS);
        return false;
    }

    // Validar que el ID sea un entero válido y esté dentro del rango del catálogo [0, K-1]
    int id;
    if (!parsear_entero_estricto(campos[0], &id) || id < 0 || id >= k) {
        fprintf(stderr, "Error en '%s' (línea %ld): ID inválido o fuera de rango [0..%d].\n",
                nombre_fichero, num_linea, k - 1);
        return false;
    }

    // Validar que la fecha tenga formato AAAA-MM-DD
    const char *fecha = campos[1];
    if (!validar_formato_fecha(fecha)) {
        fprintf(stderr, "Error en '%s' (línea %ld): formato de fecha inválido ('%s').\n",
                nombre_fichero, num_linea, fecha);
        return false;
    }

    SensorStats *sensor = &catalogo[id];
    sensor->lineas++;

    // Recorrer las 24 columnas horarias (H01..H24) validando y actualizando a la vez
    for (int i = 0; i < 24; i++) {
        const char *campo_hora = campos[i + 2];
        int hora_actual = i + 1;

        // Si el campo está vacío, contabilizar como medida ausente y continuar
        if (campo_hora[0] == '\0') {
            sensor->ausentes++;
            continue;
        }

        // Si no está vacío, validar que sea un número real (double) válido
        double val;
        if (!parsear_double_estricto(campo_hora, &val)) {
            fprintf(stderr, "Error en '%s' (línea %ld): valor numérico inválido en H%02d ('%s').\n",
                    nombre_fichero, num_linea, hora_actual, campo_hora);
            return false;
        }

        // Si es la primera medida presente de este sensor, inicializar mínimo y máximo
        if (sensor->presentes == 0) {
            sensor->min_val = val;
            strcpy(sensor->fecha_min, fecha);
            sensor->hora_min = hora_actual;

            sensor->max_val = val;
            strcpy(sensor->fecha_max, fecha);
            sensor->hora_max = hora_actual;
        } else {
            // Actualizar mínimo si el valor es menor, o empate con fecha anterior / hora menor
            int cmp_min = strcmp(fecha, sensor->fecha_min);
            if (val < sensor->min_val ||
                (val == sensor->min_val && (cmp_min < 0 || (cmp_min == 0 && hora_actual < sensor->hora_min)))) {
                sensor->min_val = val;
                strcpy(sensor->fecha_min, fecha);
                sensor->hora_min = hora_actual;
            }

            // Actualizar máximo si el valor es mayor, o empate con fecha anterior / hora menor
            int cmp_max = strcmp(fecha, sensor->fecha_max);
            if (val > sensor->max_val ||
                (val == sensor->max_val && (cmp_max < 0 || (cmp_max == 0 && hora_actual < sensor->hora_max)))) {
                sensor->max_val = val;
                strcpy(sensor->fecha_max, fecha);
                sensor->hora_max = hora_actual;
            }
        }

        sensor->presentes++;
    }

    return true;
}

// Función principal de la Fase 3 (llamada desde main): Orquesta la validación de la
// cabecera y el recorrido línea a línea en una sola pasada del fichero de medidas.
bool procesar_fichero_datos(FILE *fp, const char *nombre_fichero, SensorStats *catalogo, int k) {
    // Validar la cabecera del fichero antes de procesar registros
    if (!validar_cabecera_datos(fp, nombre_fichero)) {
        return false;
    }

    char linea[MAX_LINEA];
    long num_linea = 1; // La cabecera ya ocupó la línea 1

    // Leer el fichero de medidas línea a línea hasta llegar al final (EOF)
    while (fgets(linea, sizeof(linea), fp) != NULL) {
        num_linea++;
        if (ferror(fp)) {
            fprintf(stderr, "Error al leer el fichero de datos '%s' (línea %ld).\n",
                    nombre_fichero, num_linea);
            return false;
        }

        bool tiene_salto = (strchr(linea, '\n') != NULL);
        bool es_eof = (feof(fp) != 0);

        // Validar y acumular las medidas de la línea actual; abortar si hay error de formato
        if (!procesar_linea_datos(linea, tiene_salto, es_eof, nombre_fichero, num_linea, catalogo, k)) {
            return false;
        }
    }

    if (ferror(fp)) {
        fprintf(stderr, "Error al leer el fichero de datos '%s' (línea %ld).\n",
                nombre_fichero, num_linea + 1);
        return false;
    }

    return true;
}
