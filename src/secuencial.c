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

    // Fase 1: Validar argumentos y abrir ficheros
    if (!validar_parametros(argc, argv, &fp_catalogo, &fp_datos)) {
        return EXIT_FAILURE;
    }

    // Fase 2: Cargar y validar catalogo.csv en memoria RAM
    int k = 0;
    SensorStats *catalogo = cargar_catalogo(fp_catalogo, argv[1], &k);
    fclose(fp_catalogo);

    if (catalogo == NULL) {
        fclose(fp_datos);
        return EXIT_FAILURE;
    }
    
    // Fase 3: Leer y procesar el fichero de datos línea a línea
    bool datos_ok = procesar_fichero_datos_secuencial(fp_datos, argv[2], catalogo, k);
    
    // Cerramos el descriptor de datos tanto si hubo error como si terminó correctamente
    fclose(fp_datos);

    // Si hubo algún error de formato en los datos, liberar catálogo y salir con fallo
    if (!datos_ok) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }

    // Fase 4: Validar invariantes e imprimir la tabla TSV por stdout
    if (!imprimir_resultados(catalogo, k)) {
        liberar_catalogo(catalogo, k);
        return EXIT_FAILURE;
    }
    
    // Liberación final de la memoria dinámica del catálogo
    liberar_catalogo(catalogo, k);
    return EXIT_SUCCESS;
}
