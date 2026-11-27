CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L
OPTFLAGS = -O2
DBGFLAGS = -O2 -g

TARGET = secuencial
SRCS = secuencial.c params.c catalogo.c csv_functions.c fichero_datos.c impresion_resultado.c
OBJS = $(SRCS:.c=.o)

.PHONY: all debug clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(OPTFLAGS) $(SRCS) -o $(TARGET)

debug: $(SRCS)
	$(CC) $(CFLAGS) $(DBGFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o callgrind.out*
