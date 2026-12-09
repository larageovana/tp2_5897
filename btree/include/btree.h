#ifndef BTREE_H
#define BTREE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define ORDEM 2
#define MAX_CHAVES (2 * ORDEM)
#define MAX_FILHOS (MAX_CHAVES + 1)
#define PAGINA_NULA (-1)
typedef struct
{
    int quantidade;
    int chaves[MAX_CHAVES];
    int64_t offsets_dados[MAX_CHAVES];
    int filhos[MAX_FILHOS]; /* números de páginas em indice.dat */
    bool folha;
} PaginaB;
typedef struct
{
    int raiz;
    int proxima_pagina;
} CabecalhoIndice;
typedef struct
{
    bool promoveu;
    int chave;
    int64_t offset_dados;
    int nova_pagina_direita;
} Promocao;
typedef struct
{
    FILE *arquivo;
    CabecalhoIndice cabecalho;
} ArvoreB;
bool btree_criar(const char *, ArvoreB *);
bool btree_abrir(const char *, ArvoreB *);
void btree_fechar(ArvoreB *);
bool btree_ler_pagina(ArvoreB *, int, PaginaB *);
bool btree_escrever_pagina(ArvoreB *, int, const PaginaB *);
int btree_alocar_pagina(ArvoreB *, const PaginaB *);
bool btree_buscar(ArvoreB *, int, int64_t *);
bool btree_inserir(ArvoreB *, int, int64_t);
bool btree_remover(ArvoreB *, int);
void btree_imprimir(ArvoreB *);
#endif
