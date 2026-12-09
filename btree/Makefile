CC=gcc
CFLAGS=-std=c11 -Wall -Wextra -Wpedantic -O0 -g
INCLUDES=-Iinclude
SRC=src/btree.c src/banco.c
all: mini_banco
mini_banco: $(SRC) src/main.c
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) src/main.c -o mini_banco
test-infra: $(SRC) tests/test_infra.c
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) tests/test_infra.c -o test_infra
	./test_infra
test-alunos: $(SRC) tests/test_alunos.c
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) tests/test_alunos.c -o test_alunos
	./test_alunos
clean:
	rm -f mini_banco test_infra test_alunos data/*.dat
.PHONY: all test-infra test-alunos clean
