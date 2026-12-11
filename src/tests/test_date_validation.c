/*
 * Prueba la validación de fechas reales y que el lector de medidas exija
 * terminadores de línea en la cabecera y en cada registro.
 */
#include "../common/catalogo.h"
#include "../implementaciones/secuencial/fichero_datos_secuencial.h"
#include <assert.h>
#include <stdio.h>

static const char CABECERA[] =
    "ID,FECHA,H01,H02,H03,H04,H05,H06,H07,H08,H09,H10,H11,H12,"
    "H13,H14,H15,H16,H17,H18,H19,H20,H21,H22,H23,H24\n";

// Construye una fila con la fecha indicada y ejecuta el recorrido secuencial.
static bool procesa_fecha(const char *fecha, bool terminar_fila) {
    FILE *fp = tmpfile();
    assert(fp != NULL);

    fputs(CABECERA, fp);
    fprintf(fp, "0,%s,1", fecha);
    for (int i = 0; i < 23; i++) {
        fputc(',', fp);
    }
    if (terminar_fila) {
        fputc('\n', fp);
    }
    rewind(fp);

    SensorStats catalogo[1] = {0};
    bool resultado = procesar_fichero_datos_secuencial(fp, "fechas.csv", catalogo, 1);
    fclose(fp);
    return resultado;
}

// Verifica que una cabecera sin su '\n' final sea rechazada.
static bool procesa_cabecera_sin_salto(void) {
    FILE *fp = tmpfile();
    assert(fp != NULL);

    fwrite(CABECERA, 1, sizeof(CABECERA) - 2, fp);
    rewind(fp);

    SensorStats catalogo[1] = {0};
    bool resultado = procesar_fichero_datos_secuencial(fp, "fechas.csv", catalogo, 1);
    fclose(fp);
    return resultado;
}

int main(void) {
    // Fechas bisiestas y días válidos.
    assert(procesa_fecha("1991-01-01", true));
    assert(procesa_fecha("2000-02-29", true));
    assert(procesa_fecha("2024-02-29", true));
    assert(procesa_fecha("1900-02-28", true));

    // Años, meses, días y formatos que no representan fechas válidas.
    assert(!procesa_fecha("0000-01-01", true));
    assert(!procesa_fecha("1900-02-29", true));
    assert(!procesa_fecha("2023-02-29", true));
    assert(!procesa_fecha("2024-04-31", true));
    assert(!procesa_fecha("2024-13-01", true));
    assert(!procesa_fecha("2024-00-15", true));
    assert(!procesa_fecha("2024-01-00", true));
    assert(!procesa_fecha("2024-01-32", true));
    assert(!procesa_fecha("20a4-01-01", true));
    assert(!procesa_fecha("2024-01-01", false));
    assert(!procesa_cabecera_sin_salto());

    return 0;
}
