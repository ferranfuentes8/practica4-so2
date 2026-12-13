CC = gcc
CPPFLAGS = -Icommon -Iimplementaciones/secuencial
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L
OPTFLAGS = -O2
DBGFLAGS = -O2 -g

COMMON_SRCS = common/catalogo.c common/csv_functions.c common/fichero_datos.c \
              common/procesamiento_fila.c common/impresion_resultado.c

# Cada ejecutable enlaza su punto de entrada y módulos propios con los comunes.
SECUENCIAL_SRCS = secuencial.c implementaciones/secuencial/params_secuencial.c \
                  implementaciones/secuencial/fichero_datos_secuencial.c $(COMMON_SRCS)

PARALELO_SRCS = paralelo.c implementaciones/paralelo/estado_paralelo.c \
                implementaciones/paralelo/paralelo_workers.c \
                implementaciones/paralelo/params_paralelo.c $(COMMON_SRCS)

PRODCONS_SRCS = prodcons.c implementaciones/prodcons/params_prodcons.c \
                implementaciones/prodcons/buffer_monitor.c \
                implementaciones/prodcons/prodcons_workers.c $(COMMON_SRCS)

# all construye las tres versiones independientes; debug las recompila con símbolos.
.PHONY: all debug test clean

all: secuencial paralelo prodcons

test: all
	CC="$(CC)" sh tests/run_tests.sh

secuencial: $(SECUENCIAL_SRCS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OPTFLAGS) $(SECUENCIAL_SRCS) -o $@

paralelo: $(PARALELO_SRCS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OPTFLAGS) -Iimplementaciones/paralelo \
		$(PARALELO_SRCS) -pthread -o $@

prodcons: $(PRODCONS_SRCS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OPTFLAGS) -Iimplementaciones/prodcons \
		$(PRODCONS_SRCS) -pthread -o $@

debug:
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DBGFLAGS) $(SECUENCIAL_SRCS) -o secuencial
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DBGFLAGS) -Iimplementaciones/paralelo \
		$(PARALELO_SRCS) -pthread -o paralelo
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DBGFLAGS) -Iimplementaciones/prodcons \
		$(PRODCONS_SRCS) -pthread -o prodcons

clean:
	rm -f secuencial paralelo prodcons *.o common/*.o implementaciones/secuencial/*.o \
		implementaciones/paralelo/*.o implementaciones/prodcons/*.o callgrind.out*
