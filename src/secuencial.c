/*
 * Punto de entrada de la implementación secuencial: abre las entradas,
 * procesa el catálogo y las medidas, imprime el resultado y libera recursos.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "params_secuencial.h"
#include "catalogo.h"
#include "fichero_datos_secuencial.h"
#include "impresion_resultado.h"

int main(int argc, char *argv[]) {
    FILE *fp_catalogo = NULL;
    FILE *fp_datos = NULL;

    // Fase 1: validar argumentos y abrir ambos ficheros.
    if (!validar_parametros(argc, argv, &fp_catalogo, &fp_datos)) {
        return EXIT_FAILURE;
    }

    // Fase 2: cargar el catálogo; sus IDs consecutivos sirven como índices.
    int k = 0;
    SensorStats *catalogo = cargar_catalogo(fp_catalogo, argv[1], &k);
    fclose(fp_catalogo);

    if (catalogo == NULL) {
        fclose(fp_datos);
        return EXIT_FAILURE;
    }
    
    // Fase 3: procesar las medidas en orden, actualizando el catálogo directamente.
    bool datos_ok = procesar_fichero_datos_secuencial(fp_datos, argv[2], catalogo, k);
    
    // El fichero de medidas ya no se necesita, tanto si el procesamiento tuvo éxito como si falló.
    fclose(fp_datos);

    // No imprimir una tabla parcial si alguna fila no era válida.
    if (!datos_ok) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }

    // Fase 4: validar las cuentas acumuladas e imprimir el TSV.
    if (!imprimir_resultados(catalogo, k)) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }
    
    // Liberación final de la memoria dinámica del catálogo
    liberar_catalogo(catalogo, k);
    return EXIT_SUCCESS;
}
