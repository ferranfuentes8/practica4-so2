/*
 * Pruebas unitarias de las conversiones numéricas estrictas: formatos válidos,
 * límites de int, espacios, notación no decimal y valores double no representables.
 */
#include "../common/csv_functions.h"
#include <assert.h>
#include <limits.h>

// Ejecuta un caso de conversión entera y comprueba tanto aceptación como resultado.
static void comprobar_entero(const char *texto, bool esperado, int valor_esperado) {
    int valor = 0;
    bool valido = parsear_entero_estricto(texto, &valor);

    assert(valido == esperado);
    if (esperado) {
        assert(valor == valor_esperado);
    }
}

// Ejecuta un caso de conversión real; compara el valor solo para entradas válidas.
static void comprobar_double(const char *texto, bool esperado, double valor_esperado) {
    double valor = 0.0;
    bool valido = parsear_double_estricto(texto, &valor);

    assert(valido == esperado);
    if (esperado) {
        assert(valor == valor_esperado);
    }
}

int main(void) {
    // Casos de frontera válidos y entradas que el conversor debe rechazar.
    comprobar_entero("0", true, 0);
    comprobar_entero("+42", true, 42);
    comprobar_entero("-17", true, -17);
    comprobar_entero("2147483647", true, INT_MAX);
    comprobar_entero("-2147483648", true, INT_MIN);
    comprobar_entero("", false, 0);
    comprobar_entero(" 1", false, 0);
    comprobar_entero("1 ", false, 0);
    comprobar_entero("2147483648", false, 0);
    comprobar_entero("-2147483649", false, 0);
    comprobar_entero("999999999999999999999", false, 0);

    comprobar_double("0", true, 0.0);
    comprobar_double("-1.25", true, -1.25);
    comprobar_double("+3.", true, 3.0);
    comprobar_double(".5", true, 0.5);
    comprobar_double("1e3", true, 1000.0);
    comprobar_double("-1.2E-3", true, -0.0012);
    comprobar_double("", false, 0.0);
    comprobar_double(" 1", false, 0.0);
    comprobar_double("1 ", false, 0.0);
    comprobar_double("NaN", false, 0.0);
    comprobar_double("inf", false, 0.0);
    comprobar_double("0x1p2", false, 0.0);
    comprobar_double("1.0x", false, 0.0);
    comprobar_double(".", false, 0.0);
    comprobar_double("1e", false, 0.0);
    comprobar_double("1e9999", false, 0.0);
    comprobar_double("1e-9999", false, 0.0);

    return 0;
}
