#include "../catalogo.h"
#include "../fichero_datos.h"
#include <assert.h>
#include <stdio.h>

static const char CABECERA[] =
    "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
    "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24\n";

static bool procesa_fecha(const char *fecha) {
    FILE *fp = tmpfile();
    assert(fp != NULL);

    fputs(CABECERA, fp);
    fprintf(fp, "0,%s,1", fecha);
    for (int i = 0; i < 23; i++) {
        fputc(',', fp);
    }
    fputc('\n', fp);
    rewind(fp);

    SensorStats catalogo[1] = {0};
    bool resultado = procesar_fichero_datos(fp, "fechas.csv", catalogo, 1);
    fclose(fp);
    return resultado;
}

int main(void) {
    assert(procesa_fecha("1991-01-01"));
    assert(procesa_fecha("2000-02-29"));
    assert(procesa_fecha("2024-02-29"));
    assert(procesa_fecha("1900-02-28"));

    assert(!procesa_fecha("0000-01-01"));
    assert(!procesa_fecha("1900-02-29"));
    assert(!procesa_fecha("2023-02-29"));
    assert(!procesa_fecha("2024-04-31"));
    assert(!procesa_fecha("2024-13-01"));
    assert(!procesa_fecha("2024-00-15"));
    assert(!procesa_fecha("2024-01-00"));
    assert(!procesa_fecha("2024-01-32"));
    assert(!procesa_fecha("20a4-01-01"));

    return 0;
}
