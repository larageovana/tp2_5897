#include "../include/banco.h"
#include "../include/btree.h"
#include <assert.h>
#include <stdio.h>
int main(void){remove("data/teste_dados.dat");ArquivoDados d;assert(dados_abrir("data/teste_dados.dat",&d));Registro r={10,"Teste","Computacao",1};int64_t off;assert(dados_inserir(&d,&r,&off));Registro x;assert(dados_ler(&d,off,&x));assert(x.id==10);dados_fechar(&d);remove("data/teste_dados.dat");remove("data/teste_indice.dat");ArvoreB a;assert(btree_criar("data/teste_indice.dat",&a));PaginaB p={0};p.quantidade=2;p.chaves[0]=10;p.chaves[1]=20;p.folha=true;for(int i=0;i<MAX_FILHOS;i++)p.filhos[i]=PAGINA_NULA;int n=btree_alocar_pagina(&a,&p);assert(n==0);PaginaB l;assert(btree_ler_pagina(&a,n,&l));assert(l.chaves[1]==20);btree_fechar(&a);remove("data/teste_indice.dat");printf("Infraestrutura OK.\n");return 0;}
