#define _GNU_SOURCE
#include "../catalogo.h"
#include "../fichero_datos.h"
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

static int close_reader(void *cookie) {
    free(cookie);
    return 0;
}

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
    assert(!procesar_fichero_datos(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, 5);
    assert(!procesar_fichero_datos(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, strlen(header) + 5);
    assert(!procesar_fichero_datos(stream, "datos", catalogo, 1));
    fclose(stream);

    stream = open_failing_stream(content, strlen(content));
    assert(!procesar_fichero_datos(stream, "datos", catalogo, 1));
    fclose(stream);
}

int main(void) {
    test_catalog_read_errors();
    test_data_read_errors();
    return 0;
}
