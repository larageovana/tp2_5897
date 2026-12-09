Crie um comando do terminal para executar
No terminal do VS Code, abra a pasta btree do projeto e execute:

Linux / macOS / WSL:

make clean && make && ./mini_banco

Windows (MinGW):

mingw32-make clean && mingw32-make && mini_banco.exe

Se estiver usando o terminal do VS Code no Windows com GCC, também pode executar:

gcc -std=c11 -Wall -Wextra -Iinclude src/main.c src/banco.c src/btree.c -o mini_banco.exe

E depois:

.\mini_banco.exe

Importante: execute os comandos dentro da pasta btree, onde está o Makefile.