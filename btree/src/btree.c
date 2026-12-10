#include "../include/btree.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
- FUNÇÕES DE APOIO À PERSISTÊNCIA
- ============================================================ */

static long offset_pagina(int numero)
{
    int tamanho_do_cabecalho = 64;
    int tamanho_de_uma_pagina = 4096;

    long offset = tamanho_do_cabecalho + (numero * tamanho_de_uma_pagina);
    return offset;
}

static void pagina_inicializar(PaginaB *pagina, bool folha)
{
    pagina->quantidade = 0;
    pagina->folha = folha;
    for(int i = 0; i < MAX_CHAVES; i++){
        pagina->chaves[i] = 0;
        pagina->offsets_dados[i] = -1;
    }
    for(int i = 0; i < MAX_FILHOS; i++){
        pagina->filhos[i] = PAGINA_NULA;
    }
}

static bool salvar_cabecalho(ArvoreB *arvore)
{
    fseek(arvore->arquivo, 0, SEEK_SET);
    size_t escritos = fwrite(&arvore->cabecalho, sizeof(arvore->cabecalho), 1, arvore->arquivo);
    if(escritos != 1){
        return false;
    }
    fflush(arvore->arquivo);
    return true;
}

/* ============================================================
- CRIAÇÃO / ABERTURA / FECHAMENTO
- ============================================================ */

bool btree_criar(const char *nome_arquivo, ArvoreB *arvore)
{
    arvore->arquivo = fopen(nome_arquivo, "wb+");
    if(arvore->arquivo == NULL){
        return false;
    }
    arvore->cabecalho.raiz = PAGINA_NULA;
    arvore->cabecalho.proxima_pagina = 0;
    bool resultado = salvar_cabecalho(arvore);
    return resultado;
}

bool btree_abrir(const char *nome_arquivo, ArvoreB *arvore)
{
    arvore->arquivo = fopen(nome_arquivo, "r+b");

    if(arvore->arquivo == NULL){
        return btree_criar(nome_arquivo, arvore);
    }

    rewind(arvore->arquivo);

    if(fread(
        &arvore->cabecalho,
        sizeof(CabecalhoIndice),
        1,
        arvore->arquivo
    ) != 1){
        fclose(arvore->arquivo);
        arvore->arquivo = NULL;
        return false;
    }

    return true;
}

void btree_fechar(ArvoreB *arvore)
{
    if(arvore != NULL && arvore->arquivo != NULL){
        salvar_cabecalho(arvore);
        fclose(arvore->arquivo);
        arvore->arquivo = NULL;
    }
}

/* ============================================================
- LEITURA / ESCRITA DE PÁGINAS
- ============================================================ */

bool btree_ler_pagina(ArvoreB *arvore, int numero, PaginaB *pagina)
{
    if(
        arvore == NULL ||
        arvore->arquivo == NULL ||
        pagina == NULL ||
        numero < 0
    ){
        return false;
    }

    if(fseek(arvore->arquivo, offset_pagina(numero), SEEK_SET) != 0){
        return false;
    }

    return fread(pagina, sizeof(PaginaB), 1, arvore->arquivo) == 1;
}

bool btree_escrever_pagina(
    ArvoreB *arvore,
    int numero,
    const PaginaB *pagina
)
{
    if(
        arvore == NULL ||
        arvore->arquivo == NULL ||
        pagina == NULL ||
        numero < 0
    ){
        return false;
    }

    if(fseek(arvore->arquivo, offset_pagina(numero), SEEK_SET) != 0){
        return false;
    }

    if(fwrite(pagina, sizeof(PaginaB), 1, arvore->arquivo) != 1){
        return false;
    }

    fflush(arvore->arquivo);
    return true;
}

int btree_alocar_pagina(ArvoreB *arvore, const PaginaB *pagina)
{
    if(arvore == NULL || arvore->arquivo == NULL || pagina == NULL){
        return PAGINA_NULA;
    }

    int numero = arvore->cabecalho.proxima_pagina;
    arvore->cabecalho.proxima_pagina++;

    if(!btree_escrever_pagina(arvore, numero, pagina)){
        return PAGINA_NULA;
    }

    if(!salvar_cabecalho(arvore)){
        return PAGINA_NULA;
    }

    return numero;
}

/* ============================================================
- LOCALIZAÇÃO DA POSIÇÃO
- ============================================================ */

static int encontrar_posicao(const PaginaB *pagina, int chave)
{
    int i = 0;
    while(i < pagina->quantidade && chave > pagina->chaves[i]){
        i++;
    }
    return i;
}

/* ============================================================
- INSERÇÃO EM PÁGINA SEM OVERFLOW
- ============================================================ */

static bool inserir_na_pagina_sem_overflow(
    PaginaB *pagina,
    int posicao,
    int chave,
    int64_t offset_dados,
    int filho_direito
)
{
    if(pagina->quantidade >= MAX_CHAVES){
        return false;
    }

    for(int i = pagina->quantidade - 1; i >= posicao; i--){
        pagina->chaves[i + 1] = pagina->chaves[i];
        pagina->offsets_dados[i + 1] = pagina->offsets_dados[i];
    }

    for(int i = pagina->quantidade; i >= posicao + 1; i--){
        pagina->filhos[i + 1] = pagina->filhos[i];
    }

    pagina->chaves[posicao] = chave;
    pagina->offsets_dados[posicao] = offset_dados;
    pagina->filhos[posicao + 1] = filho_direito;
    pagina->quantidade++;

    return true;
}

/* ============================================================
- SPLIT
- ============================================================ */

static Promocao dividir_e_inserir(
    ArvoreB *arvore,
    int numero_pagina,
    PaginaB *pagina,
    int posicao,
    int chave,
    int64_t offset_dados,
    int filho_direito
)
{
    Promocao resultado = {
        .promoveu = false,
        .chave = 0,
        .offset_dados = -1,
        .nova_pagina_direita = PAGINA_NULA
    };

    int chavesTemp[MAX_CHAVES + 1];
    int64_t offsetsTemp[MAX_CHAVES + 1];
    int filhosTemp[MAX_FILHOS + 1];

    for(int i = 0; i < MAX_CHAVES; i++){
        chavesTemp[i] = pagina->chaves[i];
        offsetsTemp[i] = pagina->offsets_dados[i];
    }
    for(int i = 0; i < MAX_FILHOS; i++){
        filhosTemp[i] = pagina->filhos[i];
    }

    for(int i = MAX_CHAVES - 1; i >= posicao; i--){
        chavesTemp[i + 1] = chavesTemp[i];
        offsetsTemp[i + 1] = offsetsTemp[i];
    }
    for(int i = MAX_CHAVES; i >= posicao + 1; i--){
        filhosTemp[i + 1] = filhosTemp[i];
    }

    chavesTemp[posicao] = chave;
    offsetsTemp[posicao] = offset_dados;
    filhosTemp[posicao + 1] = filho_direito;

    int m = MAX_CHAVES / 2;

    int chave_promovida = chavesTemp[m];
    int64_t offset_promovido = offsetsTemp[m];

    bool era_folha = pagina->folha;
    pagina_inicializar(pagina, era_folha);
    pagina->quantidade = m;

    for(int i = 0; i < m; i++){
        pagina->chaves[i] = chavesTemp[i];
        pagina->offsets_dados[i] = offsetsTemp[i];
    }
    if(!era_folha){
        for(int i = 0; i <= m; i++){
            pagina->filhos[i] = filhosTemp[i];
        }
    }

    if(!btree_escrever_pagina(arvore, numero_pagina, pagina)){
        return resultado;
    }

    PaginaB nova_pagina;
    pagina_inicializar(&nova_pagina, era_folha);
    nova_pagina.quantidade = MAX_CHAVES - m;

    for(int i = 0; i < nova_pagina.quantidade; i++){
        nova_pagina.chaves[i] = chavesTemp[m + 1 + i];
        nova_pagina.offsets_dados[i] = offsetsTemp[m + 1 + i];
    }
    if(!era_folha){
        for(int i = 0; i <= nova_pagina.quantidade; i++){
            nova_pagina.filhos[i] = filhosTemp[m + 1 + i];
        }
    }

    int numero_direita = btree_alocar_pagina(arvore, &nova_pagina);
    if(numero_direita == PAGINA_NULA){
        return resultado;
    }

    resultado.promoveu = true;
    resultado.chave = chave_promovida;
    resultado.offset_dados = offset_promovido;
    resultado.nova_pagina_direita = numero_direita;

    return resultado;
}

/* ============================================================
- INSERÇÃO RECURSIVA
- ============================================================ */

static Promocao inserir_recursivo(
    ArvoreB *arvore,
    int numero_pagina,
    int chave,
    int64_t offset_dados
)
{
    Promocao resultado = {
        .promoveu = false,
        .chave = 0,
        .offset_dados = -1,
        .nova_pagina_direita = PAGINA_NULA
    };

    PaginaB pagina;
    if(!btree_ler_pagina(arvore, numero_pagina, &pagina)){
        return resultado;
    }

    int posicao = encontrar_posicao(&pagina, chave);

    if(posicao < pagina.quantidade && pagina.chaves[posicao] == chave){
        return resultado;
    }

    if(pagina.folha){
        if(pagina.quantidade < MAX_CHAVES){
            inserir_na_pagina_sem_overflow(&pagina, posicao, chave, offset_dados, PAGINA_NULA);
            btree_escrever_pagina(arvore, numero_pagina, &pagina);
            return resultado;
        }else{
            return dividir_e_inserir(arvore, numero_pagina, &pagina, posicao, chave, offset_dados, PAGINA_NULA);
        }
    }

    int numero_filho = pagina.filhos[posicao];
    Promocao promocao = inserir_recursivo(
        arvore,
        numero_filho,
        chave,
        offset_dados
    );

    if(!promocao.promoveu){
        return resultado;
    }

    int pos_pai = encontrar_posicao(&pagina, promocao.chave);

    if(pagina.quantidade < MAX_CHAVES){
        inserir_na_pagina_sem_overflow(&pagina, pos_pai, promocao.chave, promocao.offset_dados, promocao.nova_pagina_direita);
        btree_escrever_pagina(arvore, numero_pagina, &pagina);
        return resultado;
    }else{
        return dividir_e_inserir(
            arvore,
            numero_pagina,
            &pagina,
            pos_pai,
            promocao.chave,
            promocao.offset_dados,
            promocao.nova_pagina_direita
        );
    }
}

/* ============================================================
- BUSCA
- ============================================================ */

bool btree_buscar(
    ArvoreB *arvore,
    int chave,
    int64_t *offset_dados
)
{
    int numero_pagina = arvore->cabecalho.raiz;

    while(numero_pagina != PAGINA_NULA){
        PaginaB pagina;
        if(!btree_ler_pagina(arvore, numero_pagina, &pagina)){
            return false;
        }

        int posicao = encontrar_posicao(&pagina, chave);

        if(posicao < pagina.quantidade && pagina.chaves[posicao] == chave){
            if(offset_dados != NULL){
                *offset_dados = pagina.offsets_dados[posicao];
            }
            return true;
        }

        if(pagina.folha){
            return false;
        }

        numero_pagina = pagina.filhos[posicao];
    }

    return false;
}

/* ============================================================
- INSERÇÃO PÚBLICA
- ============================================================ */

bool btree_inserir(
    ArvoreB *arvore,
    int chave,
    int64_t offset_dados
)
{
    if(arvore->cabecalho.raiz == PAGINA_NULA){
        PaginaB pagina;
        pagina_inicializar(&pagina, true);

        pagina.quantidade = 1;
        pagina.chaves[0] = chave;
        pagina.offsets_dados[0] = offset_dados;

        int numero = btree_alocar_pagina(arvore, &pagina);
        if(numero == PAGINA_NULA){
            return false;
        }

        arvore->cabecalho.raiz = numero;
        return salvar_cabecalho(arvore);
    }

    int raiz_antiga = arvore->cabecalho.raiz;
    Promocao promocao = inserir_recursivo(arvore, raiz_antiga, chave, offset_dados);

    if(!promocao.promoveu){
        return true;
    }

    PaginaB nova_raiz;
    pagina_inicializar(&nova_raiz, false);

    nova_raiz.quantidade = 1;
    nova_raiz.chaves[0] = promocao.chave;
    nova_raiz.offsets_dados[0] = promocao.offset_dados;
    nova_raiz.filhos[0] = raiz_antiga;
    nova_raiz.filhos[1] = promocao.nova_pagina_direita;

    int numero_nova_raiz = btree_alocar_pagina(arvore, &nova_raiz);
    if(numero_nova_raiz == PAGINA_NULA){
        return false;
    }

    arvore->cabecalho.raiz = numero_nova_raiz;
    return salvar_cabecalho(arvore);
}

/* ============================================================
- REMOÇÃO
- ============================================================ */

/* Desce pelo último ponteiro de filho (índice pag.quantidade) até uma folha
 * e retorna a última chave e seu offset (índice pag.quantidade - 1). */

static int pegar_predecessor(ArvoreB *arvore, int num_pagina, int *chave_pred, int64_t *offset_pred){
    PaginaB pag;
    btree_ler_pagina(arvore, num_pagina, &pag);

    while(!pag.folha){
        num_pagina = pag.filhos[pag.quantidade];
        btree_ler_pagina(arvore, num_pagina, &pag);
    }

    *chave_pred = pag.chaves[pag.quantidade - 1];
    *offset_pred = pag.offsets_dados[pag.quantidade - 1];
    return num_pagina;
}

/* Desloca chaves e offsets de idx + 1 até quantidade - 1 uma posição para a esquerda,
 * zera o último slot válido e decrementa quantidade. */

static void tirar_chave(PaginaB *pag, int pos)
{
    for(int i = pos; i < pag->quantidade - 1; i++){
        pag->chaves[i] = pag->chaves[i + 1];
        pag->offsets_dados[i] = pag->offsets_dados[i + 1];
    }

    pag->chaves[pag->quantidade - 1] = 0;
    pag->offsets_dados[pag->quantidade - 1] = -1;
    pag->quantidade--;
}

/* Move uma chave de esq (índice esq->quantidade - 1) para pai (idx_filho - 1),
 * move a chave de pai (idx_filho - 1) para o índice 0 de filho, ajusta ponteiros
 * de filhos se não for folha e grava as três páginas no arquivo. */

static void redistribuirEsquerdo(ArvoreB *arvore, int numPai, PaginaB *pai, int indiceFilho, int numFilho, PaginaB *filho, int numEsq, PaginaB *esq){
    for(int i = filho->quantidade - 1; i >= 0; i--){
        filho->chaves[i + 1] = filho->chaves[i];
        filho->offsets_dados[i + 1] = filho->offsets_dados[i];
    }

    if(!filho->folha){
        for(int i = filho->quantidade; i >= 0; i--){
            filho->filhos[i + 1] = filho->filhos[i];
        }

        filho->filhos[0] = esq->filhos[esq->quantidade];
        esq->filhos[esq->quantidade] = PAGINA_NULA;
    }

    filho->chaves[0] = pai->chaves[indiceFilho - 1];
    filho->offsets_dados[0] = pai->offsets_dados[indiceFilho - 1];
    filho->quantidade++;
    pai->chaves[indiceFilho - 1] = esq->chaves[esq->quantidade - 1];
    pai->offsets_dados[indiceFilho - 1] = esq->offsets_dados[esq->quantidade - 1];

    tirar_chave(esq, esq->quantidade - 1);
    btree_escrever_pagina(arvore, numEsq, esq);
    btree_escrever_pagina(arvore, numFilho, filho);
    btree_escrever_pagina(arvore, numPai, pai);
}

/* Copia pai[idx_filho] para o final de filho, copia dir[0] para pai[idx_filho],
 * remove o índice 0 de dir deslocando elementos e filhos à esquerda e grava
 * as três páginas no arquivo. */

static void redistribuirDireito(ArvoreB *arvore, int numPai, PaginaB *pai, int indiceFilho, int numFilho, PaginaB *filho, int numDir, PaginaB *dir){
    filho->chaves[filho->quantidade] = pai->chaves[indiceFilho];
    filho->offsets_dados[filho->quantidade] = pai->offsets_dados[indiceFilho];
    filho->quantidade++;

    if(!filho->folha){
        filho->filhos[filho->quantidade] = dir->filhos[0];
    }

    pai->chaves[indiceFilho] = dir->chaves[0];
    pai->offsets_dados[indiceFilho] = dir->offsets_dados[0];

    tirar_chave(dir, 0);

    if(!dir->folha){
        for(int i = 0; i <= dir->quantidade; i++){
            dir->filhos[i] = dir->filhos[i + 1];
        }

        dir->filhos[dir->quantidade + 1] = PAGINA_NULA;
    }

    btree_escrever_pagina(arvore, numFilho, filho);
    btree_escrever_pagina(arvore, numDir, dir);
    btree_escrever_pagina(arvore, numPai, pai);
}

/* Anexa pai[idx_esq] e os elementos/filhos de dir ao final de esq, reinicializa
 * dir, remove pai[idx_esq] e pai->filhos[idx_esq + 1] deslocando os itens
 * seguintes no pai e grava as três páginas no arquivo. */

static void concatenar_irmao(ArvoreB *arvore, int numPai, PaginaB *pai, int indice, int numEsq, PaginaB *esq, int numDir, PaginaB *dir){
    esq->chaves[esq->quantidade] = pai->chaves[indice];
    esq->offsets_dados[esq->quantidade] = pai->offsets_dados[indice];

    esq->quantidade++;

    for(int i = 0; i < dir->quantidade; i++){
        esq->chaves[esq->quantidade] = dir->chaves[i];
        esq->offsets_dados[esq->quantidade] = dir->offsets_dados[i];

        esq->quantidade++;
    }

    if(!esq->folha){
        int base = esq->quantidade - dir->quantidade;

        for(int i = 0; i <= dir->quantidade; i++){
            esq->filhos[base + i] = dir->filhos[i];
        }
    }

    pagina_inicializar(dir, dir->folha);

    for(int i = indice; i < pai->quantidade - 1; i++){
        pai->chaves[i] = pai->chaves[i + 1];
        pai->offsets_dados[i] = pai->offsets_dados[i + 1];
    }

    pai->chaves[pai->quantidade - 1] = 0;
    pai->offsets_dados[pai->quantidade - 1] = -1;

    for(int i = indice + 1; i < pai->quantidade; i++){
        pai->filhos[i] = pai->filhos[i + 1];
    }

    pai->filhos[pai->quantidade] = PAGINA_NULA;

    pai->quantidade--;

    btree_escrever_pagina(arvore, numEsq, esq);
    btree_escrever_pagina(arvore, numDir, dir);
    btree_escrever_pagina(arvore, numPai, pai);
}

/* Lê o filho em pai->filhos[indiceFilho]; se existir e tiver menos de m chaves,
 * carrega irmãos esquerdo (indiceFilho - 1) e direito (indiceFilho + 1) quando
 * dentro dos limites e executa redistribuição ou concatenação com o pai. */

static void tratar_underflow(ArvoreB *arvore, int numPai, PaginaB *pai, int indiceFilho){
    int m = MAX_CHAVES / 2;
    int numFilho = pai->filhos[indiceFilho];

    if(numFilho == PAGINA_NULA){
        return;
    }

    PaginaB filho;
    btree_ler_pagina(arvore, numFilho, &filho);

    // Só atua se o filho estiver abaixo do limite mínimo de chaves.
    if(filho.quantidade >= m){
        return;
    }

    PaginaB esq, dir;
    int numEsq = PAGINA_NULA;
    int numDir = PAGINA_NULA;

    // Índice do irmão esquerdo existe apenas acima de 0.
    if(indiceFilho > 0){
        numEsq = pai->filhos[indiceFilho - 1];
        btree_ler_pagina(arvore, numEsq, &esq);
    }

    // O vetor de filhos tem pai->quantidade + 1 posições válidas (0 até pai->quantidade).
    if(indiceFilho < pai->quantidade){
        numDir = pai->filhos[indiceFilho + 1];
        btree_ler_pagina(arvore, numDir, &dir);
    }

    // Prioriza emprestar do irmão esquerdo, depois do direito, e por fim concatena.
    if(numEsq != PAGINA_NULA && esq.quantidade > m){
        redistribuirEsquerdo(
            arvore, numPai, pai, indiceFilho,
            numFilho, &filho, numEsq, &esq
        );
    }
    else if(numDir != PAGINA_NULA && dir.quantidade > m){
        redistribuirDireito(
            arvore, numPai, pai, indiceFilho,
            numFilho, &filho, numDir, &dir
        );
    }
    else if(numEsq != PAGINA_NULA){
        concatenar_irmao(
            arvore, numPai, pai, indiceFilho - 1,
            numEsq, &esq, numFilho, &filho
        );
    }
    else if(numDir != PAGINA_NULA){
        concatenar_irmao(
            arvore, numPai, pai, indiceFilho,
            numFilho, &filho, numDir, &dir
        );
    }
}

/* Busca a chave em num_pagina; remove direto se for folha, troca pelo predecessor
 * em pag.filhos[pos] e remove o predecessor se estiver em nó interno, ou desce
 * para pag.filhos[pos]. Na volta, recarrega pag, ajusta o índice do filho para
 * o intervalo válido de ponteiros, chama tratar_underflow se necessário e grava pag. */

static bool remover_aux(ArvoreB *arvore, int num_pagina, int chave){
    int m = MAX_CHAVES / 2;
    PaginaB pag;

    if(!btree_ler_pagina(arvore, num_pagina, &pag)){
        return false;
    }

    int pos = encontrar_posicao(&pag, chave);
    bool achou = (pos < pag.quantidade && pag.chaves[pos] == chave);

    if(pag.folha){
        if(!achou){
            return false;
        }
        tirar_chave(&pag, pos);
        btree_escrever_pagina(arvore, num_pagina, &pag);
        return true;
    }

    if(achou){
        int pred;
        int64_t off_pred;
        // pag.filhos[pos] aponta para a subárvore à esquerda da chave em pag.chaves[pos].
        pegar_predecessor(arvore, pag.filhos[pos], &pred, &off_pred);

        pag.chaves[pos] = pred;
        pag.offsets_dados[pos] = off_pred;

        btree_escrever_pagina(arvore, num_pagina, &pag);

        if(!remover_aux(arvore, pag.filhos[pos], pred)){
            return false;
        }
    }
    else{
        int numFilho = pag.filhos[pos];

        if(numFilho == PAGINA_NULA){
            return false;
        }

        if(!remover_aux(arvore, numFilho, chave)){
            return false;
        }
    }

    // Relê a página atual após a chamada recursiva modificar a subárvore.
    btree_ler_pagina(arvore, num_pagina, &pag);

    int indice = pos;

    // Limita indice ao último ponteiro de filho válido após possíveis alterações em pag.quantidade.
    if(indice > pag.quantidade){
        indice = pag.quantidade;
    }

    if(indice >= 0 && pag.filhos[indice] != PAGINA_NULA){
        PaginaB filho;

        btree_ler_pagina(arvore, pag.filhos[indice], &filho);

        if(filho.quantidade < m){
            tratar_underflow(arvore, num_pagina, &pag, indice);
        }
    }

    btree_escrever_pagina(arvore, num_pagina, &pag);

    return true;
}

/* Verifica pré-condições, executa remover_aux na raiz e, se a raiz ficar com
 * quantidade == 0, promove raiz.filhos[0] (se não for folha) ou zera a raiz
 * no cabeçalho salvando-o no arquivo. */

bool btree_remover(
    ArvoreB *arvore,
    int chave
)
{
    if(arvore == NULL || arvore->arquivo == NULL || arvore->cabecalho.raiz == PAGINA_NULA){
        return false;
    }

    if(!remover_aux(arvore, arvore->cabecalho.raiz, chave)){
        return false;
    }

    PaginaB raiz;

    btree_ler_pagina(arvore, arvore->cabecalho.raiz, &raiz);

    // Raiz vazia com filho promove o filho único; sem filhos ou folha deixa a árvore vazia.
    if(raiz.quantidade == 0){
        if(!raiz.folha && raiz.filhos[0] != PAGINA_NULA){
            arvore->cabecalho.raiz = raiz.filhos[0];
        }
        else{
            arvore->cabecalho.raiz = PAGINA_NULA;
        }
        salvar_cabecalho(arvore);
    }
    return true;
}

/* ============================================================
- IMPRESSÃO
- ============================================================ */

static void imprimir_recursivo(
    ArvoreB *arvore,
    int numero_pagina,
    int nivel
)
{
    if(numero_pagina == PAGINA_NULA){
        return;
    }

    PaginaB pagina;

    if(!btree_ler_pagina(arvore, numero_pagina, &pagina)){
        return;
    }

    for(int i = 0; i < nivel; i++){
        printf("  ");
    }

    printf("Pagina %d: [", numero_pagina);

    for(int i = 0; i < pagina.quantidade; i++){
        if(i > 0){
            printf(" | ");
        }

        printf("%d", pagina.chaves[i]);
    }

    printf("]");

    if(pagina.folha){
        printf(" (folha)");
    }

    printf("\n");

    if(!pagina.folha){
        for(int i = 0; i <= pagina.quantidade; i++){
            imprimir_recursivo(arvore, pagina.filhos[i], nivel + 1);
        }
    }
}

void btree_imprimir(ArvoreB *arvore)
{
    if(arvore->cabecalho.raiz == PAGINA_NULA){
        printf("(arvore vazia)\n");
        return;
    }

    imprimir_recursivo(arvore, arvore->cabecalho.raiz, 0);
}
