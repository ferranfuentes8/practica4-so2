/*
 * Pruebas unitarias del estado compartido de paralelo: reserva concurrente
 * de bloques, fin de lectura, parada por error y acumulaciones sincronizadas.
 */
#define _GNU_SOURCE
#include "../implementaciones/paralelo/estado_paralelo.h"
#include "../common/fichero_datos.h"
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

static const char CABECERA[] =
    "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
    "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24\n";

typedef struct {
    EstadoParalelo *estado;
    FilaDatosParalela filas[2];
    int cantidad;
} LectorBloque;

typedef struct {
    EstadoParalelo *estado;
    int iteraciones;
} EscritorResultados;

typedef struct {
    const char *contenido;
    size_t limite_error;
    size_t posicion;
} LectorConError;

// Escribe una fila de medidas con sus 24 campos horarios ausentes.
static void escribir_fila_vacia(FILE *fp, int dia) {
    fprintf(fp, "0,2024-01-%02d", dia);
    for (int i = 0; i < 24; i++) {
        fputc(',', fp);
    }
    fputc('\n', fp);
}

// Cada hilo reserva un único bloque privado de hasta dos filas.
static void *leer_un_bloque(void *argumento) {
    LectorBloque *lector = argumento;
    if (!leer_bloque_paralelo(lector->estado, lector->filas, 2,
                              &lector->cantidad)) {
        return lector;
    }
    return NULL;
}

// Repite actualizaciones sobre el mismo sensor para forzar contención del mutex de resultados.
static void *acumular_repetidamente(void *argumento) {
    EscritorResultados *escritor = argumento;
    FilaAnalizada fila = {
        .id = 0,
        .presentes = 1,
        .ausentes = 23,
        .tiene_extremos = true,
        .min_val = 1.0,
        .hora_min = 1,
        .max_val = 1.0,
        .hora_max = 1
    };
    strcpy(fila.fecha, "2024-01-01");

    for (int i = 0; i < escritor->iteraciones; i++) {
        if (!acumular_fila_paralela(escritor->estado, &fila)) {
            return escritor;
        }
    }
    return NULL;
}

static ssize_t leer_hasta_error(void *cookie, char *buffer, size_t capacidad) {
    LectorConError *lector = cookie;
    if (lector->posicion >= lector->limite_error) {
        errno = EIO;
        return -1;
    }

    size_t restante = lector->limite_error - lector->posicion;
    if (capacidad > restante) {
        capacidad = restante;
    }
    memcpy(buffer, lector->contenido + lector->posicion, capacidad);
    lector->posicion += capacidad;
    return (ssize_t)capacidad;
}

static int cerrar_lector_con_error(void *cookie) {
    free(cookie);
    return 0;
}

static FILE *abrir_flujo_con_error(const char *contenido, size_t limite_error) {
    LectorConError *lector = malloc(sizeof(*lector));
    assert(lector != NULL);
    *lector = (LectorConError){contenido, limite_error, 0};

    cookie_io_functions_t funciones = {
        .read = leer_hasta_error,
        .close = cerrar_lector_con_error
    };
    FILE *fp = fopencookie(lector, "r", funciones);
    assert(fp != NULL);
    assert(setvbuf(fp, NULL, _IONBF, 0) == 0);
    return fp;
}

// Comprueba que hilos distintos reciben bloques contiguos sin filas duplicadas ni perdidas.
static void probar_reserva_concurrente(void) {
    FILE *fp = tmpfile();
    assert(fp != NULL);
    fputs(CABECERA, fp);
    for (int dia = 1; dia <= 5; dia++) {
        escribir_fila_vacia(fp, dia);
    }
    rewind(fp);
    assert(validar_cabecera_datos(fp, "medidas.csv"));

    SensorStats catalogo[1] = {0};
    EstadoParalelo estado;
    assert(inicializar_estado_paralelo(&estado, fp, "medidas.csv", catalogo, 1));

    pthread_t hilos[3];
    LectorBloque lectores[3] = {0};
    for (int i = 0; i < 3; i++) {
        lectores[i].estado = &estado;
        assert(pthread_create(&hilos[i], NULL, leer_un_bloque, &lectores[i]) == 0);
    }

    bool lineas_vistas[5] = {false};
    for (int i = 0; i < 3; i++) {
        void *resultado = NULL;
        assert(pthread_join(hilos[i], &resultado) == 0);
        assert(resultado == NULL);
        assert(lectores[i].cantidad >= 1 && lectores[i].cantidad <= 2);
        for (int j = 0; j < lectores[i].cantidad; j++) {
            long numero = lectores[i].filas[j].numero_linea;
            assert(numero >= 2 && numero <= 6);
            assert(!lineas_vistas[numero - 2]);
            lineas_vistas[numero - 2] = true;
        }
    }
    for (int i = 0; i < 5; i++) {
        assert(lineas_vistas[i]);
    }

    FilaDatosParalela bloque_final[2];
    int cantidad_final = -1;
    assert(leer_bloque_paralelo(&estado, bloque_final, 2, &cantidad_final));
    assert(cantidad_final == 0);
    bool hubo_error = true;
    assert(hay_error_paralelo(&estado, &hubo_error));
    assert(!hubo_error);

    assert(destruir_estado_paralelo(&estado));
    fclose(fp);
}

// Un error ya señalado impide que se asignen nuevos bloques.
static void probar_parada_por_error(void) {
    FILE *fp = tmpfile();
    assert(fp != NULL);
    fputs(CABECERA, fp);
    escribir_fila_vacia(fp, 1);
    rewind(fp);
    assert(validar_cabecera_datos(fp, "medidas.csv"));

    SensorStats catalogo[1] = {0};
    EstadoParalelo estado;
    assert(inicializar_estado_paralelo(&estado, fp, "medidas.csv", catalogo, 1));
    assert(marcar_error_paralelo(&estado));

    FilaDatosParalela bloque[2];
    int cantidad = -1;
    assert(leer_bloque_paralelo(&estado, bloque, 2, &cantidad));
    assert(cantidad == 0);
    bool hubo_error = false;
    assert(hay_error_paralelo(&estado, &hubo_error));
    assert(hubo_error);

    assert(destruir_estado_paralelo(&estado));
    fclose(fp);
}

// Verifica que actualizaciones concurrentes no pierdan contadores ni extremos.
static void probar_acumulacion_concurrente(void) {
    FILE *fp = tmpfile();
    assert(fp != NULL);
    SensorStats catalogo[1] = {0};
    EstadoParalelo estado;
    assert(inicializar_estado_paralelo(&estado, fp, "medidas.csv", catalogo, 1));

    pthread_t hilos[4];
    EscritorResultados escritores[4];
    for (int i = 0; i < 4; i++) {
        escritores[i] = (EscritorResultados){&estado, 500};
        assert(pthread_create(&hilos[i], NULL, acumular_repetidamente,
                              &escritores[i]) == 0);
    }
    for (int i = 0; i < 4; i++) {
        void *resultado = NULL;
        assert(pthread_join(hilos[i], &resultado) == 0);
        assert(resultado == NULL);
    }

    assert(catalogo[0].lineas == 2000);
    assert(catalogo[0].presentes == 2000);
    assert(catalogo[0].ausentes == 46000);
    assert(catalogo[0].min_val == 1.0);
    assert(catalogo[0].max_val == 1.0);
    assert(catalogo[0].hora_min == 1);
    assert(catalogo[0].hora_max == 1);

    assert(destruir_estado_paralelo(&estado));
    fclose(fp);
}

// Comprueba que un fallo en cualquier posición del bloque no se informe como EOF.
static void comprobar_error_de_lectura(const char *contenido, size_t limite_error,
                                       int filas_antes_del_error) {
    FILE *fp = abrir_flujo_con_error(contenido, limite_error);
    assert(validar_cabecera_datos(fp, "medidas.csv"));
    SensorStats catalogo[1] = {0};
    EstadoParalelo estado;
    assert(inicializar_estado_paralelo(&estado, fp, "medidas.csv", catalogo, 1));

    FilaDatosParalela bloque[2];
    int cantidad = 0;
    assert(!leer_bloque_paralelo(&estado, bloque, 2, &cantidad));
    assert(cantidad == filas_antes_del_error);
    bool hubo_error = false;
    assert(hay_error_paralelo(&estado, &hubo_error));
    assert(hubo_error);

    assert(destruir_estado_paralelo(&estado));
    fclose(fp);
}

// Inyecta errores tanto dentro de una fila como después de una fila completa del bloque.
static void probar_error_de_lectura(void) {
    char contenido[sizeof(CABECERA) + 128];
    size_t longitud_cabecera = sizeof(CABECERA) - 1;
    memcpy(contenido, CABECERA, longitud_cabecera);
    int longitud_fila = snprintf(contenido + longitud_cabecera,
                                 sizeof(contenido) - longitud_cabecera,
                                 "0,2024-01-01,,,,,,,,,,,,,,,,,,,,,,,,\n");
    assert(longitud_fila > 0);

    comprobar_error_de_lectura(contenido, longitud_cabecera + 5, 0);
    comprobar_error_de_lectura(contenido,
                               longitud_cabecera + (size_t)longitud_fila, 1);
}

int main(void) {
    probar_reserva_concurrente();
    probar_parada_por_error();
    probar_acumulacion_concurrente();
    probar_error_de_lectura();
    return 0;
}
