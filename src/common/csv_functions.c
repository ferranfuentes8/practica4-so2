/*
 * Implementa las operaciones CSV compartidas: limpieza de finales de línea,
 * separación que conserva campos vacíos y conversiones numéricas estrictas.
 */
#include "csv_functions.h"
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Reconoce únicamente los dígitos ASCII usados por el formato de entrada.
static bool es_digito(char c) {
    return c >= '0' && c <= '9';
}

// Acepta solo dígitos decimales con signo opcional y sin espacios.
static bool es_entero_decimal(const char *str) {
    const char *ptr = str;

    if (*ptr == '+' || *ptr == '-') {
        ptr++;
    }

    if (!es_digito(*ptr)) {
        return false;
    }

    while (es_digito(*ptr)) {
        ptr++;
    }

    return *ptr == '\0';
}

// Acepta notación decimal de base 10 con signo y exponente opcionales.
static bool es_numero_decimal(const char *str) {
    const char *ptr = str;
    bool tiene_digitos = false;

    if (*ptr == '+' || *ptr == '-') {
        ptr++;
    }

    while (es_digito(*ptr)) {
        tiene_digitos = true;
        ptr++;
    }

    if (*ptr == '.') {
        ptr++;
        while (es_digito(*ptr)) {
            tiene_digitos = true;
            ptr++;
        }
    }

    if (!tiene_digitos) {
        return false;
    }

    if (*ptr == 'e' || *ptr == 'E') {
        ptr++;
        if (*ptr == '+' || *ptr == '-') {
            ptr++;
        }
        if (!es_digito(*ptr)) {
            return false;
        }
        while (es_digito(*ptr)) {
            ptr++;
        }
    }

    return *ptr == '\0';
}

// Elimina terminadores '\n' finales sin alterar el contenido restante.
void limpiar_salto_linea(char *linea) {
    size_t len = strlen(linea);
    while (len > 0 && (linea[len - 1] == '\n')) {
        linea[--len] = '\0';
    }
}

// Sustituye delimitadores por NUL, conservando las columnas vacías entre comas consecutivas.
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

// Convierte una cadena decimal completa a int comprobando sintaxis y límites.
bool parsear_entero_estricto(const char *str, int *resultado) {
    if (str == NULL || resultado == NULL || !es_entero_decimal(str)) {
        return false;
    }

    errno = 0;
    char *endptr = NULL;
    long val = strtol(str, &endptr, 10);

    if (errno == ERANGE || *endptr != '\0' || val < INT_MIN || val > INT_MAX) {
        return false;
    }

    *resultado = (int)val;
    return true;
}

// Convierte una cadena decimal completa a un double finito y representable.
bool parsear_double_estricto(const char *str, double *resultado) {
    if (str == NULL || resultado == NULL || !es_numero_decimal(str)) {
        return false;
    }

    errno = 0;
    char *endptr = NULL;
    double val = strtod(str, &endptr);

    if (errno == ERANGE || *endptr != '\0' || !isfinite(val)) {
        return false;
    }

    *resultado = val;
    return true;
}
