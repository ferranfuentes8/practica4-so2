/*
 * Valida una fila de medidas y genera un resumen independiente del orden
 * de lectura; ofrece además la operación para combinarlo con el catálogo.
 */
#include "procesamiento_fila.h"
#include "csv_functions.h"
#include <stdio.h>
#include <string.h>

#define COLS_DATOS 26

// Comprueba el formato AAAA-MM-DD y que la fecha exista en el calendario gregoriano.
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

    // Exige una fecha real del calendario gregoriano, que no tiene año cero.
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

// Valida las 26 columnas y calcula conteos y extremos diarios sin tocar el catálogo compartido.
bool analizar_fila_datos(char *linea, const char *nombre_fichero,
                         long num_linea, int k, FilaAnalizada *resultado) {
    limpiar_salto_linea(linea);

    char *campos[COLS_DATOS];
    if (separar_columnas_csv(linea, campos, COLS_DATOS) != COLS_DATOS) {
        fprintf(stderr, "Error en '%s' (línea %ld): número de columnas incorrecto (se esperaban %d).\n",
                nombre_fichero, num_linea, COLS_DATOS);
        return false;
    }

    int id;
    if (!parsear_entero_estricto(campos[0], &id) || id < 0 || id >= k) {
        fprintf(stderr, "Error en '%s' (línea %ld): ID inválido o fuera de rango [0..%d].\n",
                nombre_fichero, num_linea, k - 1);
        return false;
    }

    const char *fecha = campos[1];
    if (!validar_formato_fecha(fecha)) {
        fprintf(stderr, "Error en '%s' (línea %ld): formato de fecha inválido ('%s').\n",
                nombre_fichero, num_linea, fecha);
        return false;
    }

    // El resumen es local: solo se copia al resultado cuando todos los campos son válidos.
    FilaAnalizada fila = {0};
    fila.id = id;
    strcpy(fila.fecha, fecha);

    // Calcula los extremos de la fila; el recorrido ascendente conserva la hora menor en empates.
    for (int i = 0; i < 24; i++) {
        const char *campo_hora = campos[i + 2];
        int hora = i + 1;

        if (campo_hora[0] == '\0') {
            fila.ausentes++;
            continue;
        }

        double valor;
        if (!parsear_double_estricto(campo_hora, &valor)) {
            fprintf(stderr, "Error en '%s' (línea %ld): valor numérico inválido en H%02d ('%s').\n",
                    nombre_fichero, num_linea, hora, campo_hora);
            return false;
        }

        if (!fila.tiene_extremos) {
            fila.min_val = valor;
            fila.hora_min = hora;
            fila.max_val = valor;
            fila.hora_max = hora;
            fila.tiene_extremos = true;
        } else {
            if (valor < fila.min_val || (valor == fila.min_val && hora < fila.hora_min)) {
                fila.min_val = valor;
                fila.hora_min = hora;
            }
            if (valor > fila.max_val || (valor == fila.max_val && hora < fila.hora_max)) {
                fila.max_val = valor;
                fila.hora_max = hora;
            }
        }
        fila.presentes++;
    }

    *resultado = fila;
    return true;
}

// Combina el resumen diario con los extremos globales y los contadores del sensor.
void aplicar_fila_analizada(SensorStats *catalogo, const FilaAnalizada *fila) {
    SensorStats *sensor = &catalogo[fila->id];

    // Combina solo los extremos diarios: ningún valor interior puede mejorar los extremos globales.
    if (fila->tiene_extremos) {
        if (sensor->presentes == 0) {
            sensor->min_val = fila->min_val;
            strcpy(sensor->fecha_min, fila->fecha);
            sensor->hora_min = fila->hora_min;
            sensor->max_val = fila->max_val;
            strcpy(sensor->fecha_max, fila->fecha);
            sensor->hora_max = fila->hora_max;
        } else {
            // Si el valor empata, conserva la fecha y la hora más tempranas, sin depender del orden de lectura.
            int cmp_min = strcmp(fila->fecha, sensor->fecha_min);
            if (fila->min_val < sensor->min_val ||
                (fila->min_val == sensor->min_val &&
                 (cmp_min < 0 || (cmp_min == 0 && fila->hora_min < sensor->hora_min)))) {
                sensor->min_val = fila->min_val;
                strcpy(sensor->fecha_min, fila->fecha);
                sensor->hora_min = fila->hora_min;
            }

            int cmp_max = strcmp(fila->fecha, sensor->fecha_max);
            if (fila->max_val > sensor->max_val ||
                (fila->max_val == sensor->max_val &&
                 (cmp_max < 0 || (cmp_max == 0 && fila->hora_max < sensor->hora_max)))) {
                sensor->max_val = fila->max_val;
                strcpy(sensor->fecha_max, fila->fecha);
                sensor->hora_max = fila->hora_max;
            }
        }
    }

    sensor->lineas++;
    sensor->presentes += fila->presentes;
    sensor->ausentes += fila->ausentes;
}
