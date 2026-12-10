CC = gcc
CPPFLAGS = -Icommon -Iimplementaciones/secuencial
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L
OPTFLAGS = -O2
DBGFLAGS = -O2 -g

TARGET = secuencial
COMMON_SRCS = common/catalogo.c common/csv_functions.c common/fichero_datos.c \
              common/procesamiento_fila.c common/impresion_resultado.c
SECUENCIAL_SRCS = secuencial.c implementaciones/secuencial/params_secuencial.c \
                  implementaciones/secuencial/fichero_datos_secuencial.c $(COMMON_SRCS)

.PHONY: all debug clean

all: $(TARGET)

$(TARGET): $(SECUENCIAL_SRCS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OPTFLAGS) $(SECUENCIAL_SRCS) -o $(TARGET)

debug: $(SECUENCIAL_SRCS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DBGFLAGS) $(SECUENCIAL_SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o common/*.o implementaciones/secuencial/*.o callgrind.out*
