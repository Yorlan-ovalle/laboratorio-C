# ============================================================================
# Makefile - OrientaVida 3.0
# Compilacion verificada con GCC en modo estricto:
#   gcc -std=c99 -Wall -Wextra -Wpedantic -O2 -o bin/orientavida src/*.c -lm
# (-lm se necesita por sqrt() en las estadisticas grupales)
# ============================================================================

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -Wpedantic -O2
LIBS    = -lm
SRC     = src/main.c src/datos.c src/entrada.c src/motor.c src/escalas.c \
          src/entrevista.c src/persistencia.c src/informe.c
BIN     = bin/orientavida

all: $(BIN)

$(BIN): $(SRC)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $(BIN) $(SRC) $(LIBS)

run: $(BIN)
	./$(BIN)

clean:
	rm -rf bin

.PHONY: all run clean
