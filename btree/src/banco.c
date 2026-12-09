#include "../include/banco.h"
#include <stdio.h>
bool dados_abrir(const char *nome, ArquivoDados *dados)
{
    dados->arquivo = fopen(nome, "r+b");
    if (!dados->arquivo)
        dados->arquivo = fopen(nome, "w+b");
    return dados->arquivo != NULL;
}
void dados_fechar(ArquivoDados *dados)
{
    if (dados && dados->arquivo)
    {
        fclose(dados->arquivo);
        dados->arquivo = NULL;
    }
}
bool dados_inserir(ArquivoDados *dados, const Registro *r, int64_t *offset)
{
    if (!dados || !dados->arquivo || !r)
        return false;
    if (fseek(dados->arquivo, 0, SEEK_END) != 0)
        return false;
    long p = ftell(dados->arquivo);
    if (p < 0)
        return false;
    if (fwrite(r, sizeof(*r), 1, dados->arquivo) != 1)
        return false;
    fflush(dados->arquivo);
    if (offset)
        *offset = (int64_t)p;
    return true;
}
bool dados_ler(ArquivoDados *dados, int64_t offset, Registro *r)
{
    if (!dados || !dados->arquivo || !r)
        return false;
    if (fseek(dados->arquivo, (long)offset, SEEK_SET) != 0)
        return false;
    return fread(r, sizeof(*r), 1, dados->arquivo) == 1;
}
bool dados_marcar_removido(ArquivoDados *dados, int64_t offset)
{
    Registro r;
    if (!dados_ler(dados, offset, &r))
        return false;
    r.ativo = 0;
    if (fseek(dados->arquivo, (long)offset, SEEK_SET) != 0)
        return false;
    if (fwrite(&r, sizeof(r), 1, dados->arquivo) != 1)
        return false;
    fflush(dados->arquivo);
    return true;
}
void dados_listar(ArquivoDados *dados)
{
    if (!dados || !dados->arquivo)
        return;
    rewind(dados->arquivo);
    Registro r;
    while (fread(&r, sizeof(r), 1, dados->arquivo) == 1)
        if (r.ativo)
            printf("ID: %d | Nome: %s | Curso: %s\n", r.id, r.nome, r.curso);
}
