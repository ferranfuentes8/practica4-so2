/*
 * Inyecta errores de lectura en flujos FILE* para comprobar que catálogo
 * y medidas no confunden un fallo de E/S con un EOF normal.
 */
#define _GNU_SOURCE
#include "../common/catalogo.h"
#include "../implementaciones/secuencial/fichero_datos_secuencial.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

typedef struct {
    const char *content;
    size_t fail_at;
    size_t offset;
} failing_reader;

// Simula una lectura que entrega los bytes previos a fail_at y luego falla con EIO.
static ssize_t read_until_error(void *cookie, char *buffer, size_t size) {
    failing_reader *reader = cookie;

    if (reader->offset >= reader->fail_at) {
        errno = EIO;
        return -1;
    }

    size_t remaining = reader->fail_at - reader->offset;
    if (size > remaining) {
        size = remaining;
    }
    memcpy(buffer, reader->content + reader->offset, size);
    reader->offset += size;
    return (ssize_t)size;
}

// Libera el lector asociado al FILE* cuando fclose cierra el flujo simulado.
static int close_reader(void *cookie) {
    free(cookie);
    return 0;
}

// Crea un FILE* sin buffering para que el punto de fallo ocurra en la lectura solicitada.
static FILE *open_failing_stream(const char *content, size_t fail_at) {
    failing_reader *reader = malloc(sizeof(*reader));
    assert(reader != NULL);
    *reader = (failing_reader){content, fail_at, 0};

    cookie_io_functions_t functions = {
        .read = read_until_error,
        .close = close_reader
    };
    FILE *stream = fopencookie(reader, "r", functions);

    assert(stream != NULL);
    assert(setvbuf(stream, NULL, _IONBF, 0) == 0);
    return stream;
}

// Comprueba errores al leer la cabecera y distintas posiciones del catálogo.
static void test_catalog_read_errors(void) {
    static const char header[] = "ID,CODI_EOI,ESTACION,MAGNITUD,CONTAMINANTE,UNIDAD\n";
    static const char record[] = "0,0001,Test,1,NO2,ug/m3\n";
    char content[sizeof(header) + sizeof(record)];
    memcpy(content, header, sizeof(header) - 1);
    memcpy(content + sizeof(header) - 1, record, sizeof(record));

    int count = 0;
    FILE *stream = open_failing_stream(content, 0);
    assert(cargar_catalogo(stream, "catalogo", &count) == NULL);
    fclose(stream);

    stream = open_failing_stream(content, 5);
    assert(cargar_catalogo(stream, "catalogo", &count) == NULL);
    fclose(stream);

    stream = open_failing_stream(content, strlen(header) + 5);
    assert(cargar_catalogo(stream, "catalogo", &count) == NULL);
    fclose(stream);

    stream = open_failing_stream(content, strlen(content));
    assert(cargar_catalogo(stream, "catalogo", &count) == NULL);
    fclose(stream);
}

// Asegura que una última fila válida de 511 bytes sin '\n' se acepte.
static void test_catalog_final_line_at_limit(void) {
    static const char header[] = "ID,CODI_EOI,ESTACION,MAGNITUD,CONTAMINANTE,UNIDAD\n";
    static const char suffix[] = ",Test,1,NO2,ug/m3";
    char record[512];
    int prefix_length = snprintf(record, sizeof(record), "0,");
    assert(prefix_length == 2);
    size_t suffix_length = sizeof(suffix) - 1;
    size_t code_length = 511 - (size_t)prefix_length - suffix_length;

    memset(record + (size_t)prefix_length, 'A', code_length);
    memcpy(record + (size_t)prefix_length + code_length, suffix, suffix_length);
    record[511] = '\0';

    FILE *stream = tmpfile();
    assert(stream != NULL);
    fputs(header, stream);
    assert(fwrite(record, 1, 511, stream) == 511);
    rewind(stream);

    int count = 0;
    SensorStats *catalogo = cargar_catalogo(stream, "catalogo", &count);
    assert(catalogo != NULL);
    assert(count == 1);
    assert(strlen(catalogo[0].codi_eoi) == code_length);

    liberar_catalogo(catalogo, count);
    fclose(stream);
}

// Comprueba errores al validar la cabecera y al recorrer filas de medidas.
static void test_data_read_errors(void) {
    static const char header[] =
        "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
        "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24\n";
    char record[64];
    int record_length = snprintf(record, sizeof(record), "0,2026-01-01,1");
    assert(record_length > 0);
    for (int i = 0; i < 23; i++) {
        record[record_length++] = ',';
    }
    record[record_length++] = '\n';
    record[record_length] = '\0';

    char content[sizeof(header) + sizeof(record)];
    memcpy(content, header, sizeof(header) - 1);
    memcpy(content + sizeof(header) - 1, record, (size_t)record_length + 1);
    SensorStats catalogo[1] = {0};

    FILE *stream = open_failing_stream(content, 0);
    assert(!procesar_fichero_datos_secuencial(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, 5);
    assert(!procesar_fichero_datos_secuencial(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, strlen(header) + 5);
    assert(!procesar_fichero_datos_secuencial(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, strlen(content));
    assert(!procesar_fichero_datos_secuencial(stream, "datos", catalogo, 1));
    fclose(stream);
}

int main(void) {
    test_catalog_read_errors();
    test_catalog_final_line_at_limit();
    test_data_read_errors();
    return 0;
}
