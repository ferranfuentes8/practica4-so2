#include "csv_functions.h"
#include <stdlib.h>
#include <string.h>

void limpiar_salto_linea(char *linea) {
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n')) {
        linea[--len] = '\0';
    }
}

int separar_columnas_csv(char *linea, char **campos, int max_cols) {
    int count = 0;
    char *ptr = linea;

    while (count < max_cols) {
        campos[count++] = ptr;
        char *coma = strchr(ptr, ',');
        if (coma == NULL) {
            break; // No hay más comas en la línea
        }
        *coma = '\0'; // Cortamos la cadena en la posición de la coma
        ptr = coma + 1;
    }

    // Si después de llenar max_cols aún queda otra coma, sobran columnas
    if (strchr(ptr, ',') != NULL) {
        return -1;
    }
    return count;
}

// Convierte una cadena a número entero validando que no haya caracteres basura detrás
bool parsear_entero_estricto(const char *str, int *resultado) {
    if (str == NULL || *str == '\0') return false;

    char *endptr = NULL;
    long val = strtol(str, &endptr, 10);

    // Si no leyó ningún dígito o sobraron letras detrás, falla
    if (endptr == str || *endptr != '\0') {
        return false;
    }

    *resultado = (int)val;
    return true;
}

// Convierte una cadena a número real (double) validando que no haya caracteres basura detrás (mètodo igual al anterior pero con resoltado double en vez de int)
bool parsear_double_estricto(const char *str, double *resultado) {
    // Comprobar que el puntero no es nulo ni una cadena vacía
    if (str == NULL || *str == '\0') {
        return false;
    }

    char *endptr = NULL;
    double val = strtod(str, &endptr);

    // Si no leyó ningún dígito (endptr == str) o sobraron letras (*endptr != '\0'), falla
    if (endptr == str || *endptr != '\0') {
        return false;
    }

    *resultado = val;
    return true;
}
