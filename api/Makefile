# Compilação didática: qualquer aviso é tratado como erro.
CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -g -D_POSIX_C_SOURCE=200809L -Isrc
FONTES = $(wildcard src/model/*.c) $(wildcard src/view/*.c) $(wildcard src/http/*.c) $(wildcard src/controller/*.c)
HEADERS = $(wildcard src/model/*.h) $(wildcard src/view/*.h) $(wildcard src/http/*.h) $(wildcard src/controller/*.h) $(wildcard tests/*.h)
TESTES = $(patsubst tests/%.c,build/%,$(wildcard tests/test_*.c))
SANITIZADOS = $(patsubst tests/%.c,build/sanitize/%,$(wildcard tests/test_*.c))

.DEFAULT_GOAL := test
.PHONY: test sanitize clean

# Cada arquivo de teste tem seu próprio main e gera um executável separado.
test: $(TESTES)
	@set -e; for teste in $(TESTES); do ./$$teste; done

sanitize: $(SANITIZADOS)
	@set -e; for teste in $(SANITIZADOS); do ./$$teste; done

# Apenas este binário troca malloc por um alocador que permite simular falhas.
build/test_memoria build/sanitize/test_memoria: CFLAGS += -include tests/alocacao_controlada.h

build/test_%: tests/test_%.c $(FONTES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $< $(FONTES) -o $@

build/sanitize/test_%: tests/test_%.c $(FONTES) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer $< $(FONTES) -o $@

clean:
	rm -rf build
