    #include "../include/banco.h"
#include "../include/btree.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQUIVO_DADOS "data/dados.dat"
#define ARQUIVO_INDICE "data/indice.dat"

static ArquivoDados dados;
static ArvoreB indice;
static int banco_aberto = 0;

static void mostrar_ajuda(void)
{
    printf("\nComandos disponiveis:\n");
    printf("CREATE\n");
    printf("INSERT id \"nome\" \"curso\"\n");
    printf("SELECT id\n");
    printf("UPDATE id \"nome\" \"curso\"\n");
    printf("DELETE id\n");
    printf("LIST\n");
    printf("SHOW INDEX\n");
    printf("EXIT\n\n");
}

static void fechar_banco(void)
{
    if (banco_aberto)
    {
        btree_fechar(&indice);
        dados_fechar(&dados);
        banco_aberto = 0;
    }
}

static int abrir_banco(void)
{
    if (!dados_abrir(ARQUIVO_DADOS, &dados))
    {
        printf("Erro ao abrir o arquivo de dados.\n");
        return 0;
    }

    if (!btree_abrir(ARQUIVO_INDICE, &indice))
    {
        printf("Erro ao abrir o arquivo de indice.\n");
        dados_fechar(&dados);
        return 0;
    }

    banco_aberto = 1;
    return 1;
}

static void criar_banco(void)
{
    FILE *arquivo;

    fechar_banco();

    arquivo = fopen(ARQUIVO_DADOS, "wb+");
    if (arquivo == NULL)
    {
        printf("Nao foi possivel criar o arquivo de dados.\n");
        return;
    }
    fclose(arquivo);

    if (!btree_criar(ARQUIVO_INDICE, &indice))
    {
        printf("Nao foi possivel criar o indice.\n");
        return;
    }
    btree_fechar(&indice);

    if (abrir_banco())
        printf("Banco criado com sucesso.\n");
}

static void inserir(int id, const char *nome, const char *curso)
{
    Registro r = {0};
    int64_t offset;

    if (btree_buscar(&indice, id, NULL))
    {
        printf("Ja existe um registro com esse ID.\n");
        return;
    }

    r.id = id;
    snprintf(r.nome, sizeof(r.nome), "%s", nome);
    snprintf(r.curso, sizeof(r.curso), "%s", curso);
    r.ativo = 1;

    if (!dados_inserir(&dados, &r, &offset))
    {
        printf("Erro ao gravar o registro.\n");
        return;
    }

    if (!btree_inserir(&indice, id, offset))
    {
        /* Evita deixar um registro ativo sem entrada no indice. */
        dados_marcar_removido(&dados, offset);
        printf("Erro ao inserir a chave na Arvore B.\n");
        return;
    }

    printf("Registro inserido.\n");
}

static void selecionar(int id)
{
    int64_t offset;
    Registro r;

    if (!btree_buscar(&indice, id, &offset))
    {
        printf("Registro nao encontrado.\n");
        return;
    }

    if (!dados_ler(&dados, offset, &r) || !r.ativo)
    {
        printf("Registro removido ou invalido.\n");
        return;
    }

    printf("ID: %d\nNome: %s\nCurso: %s\n", r.id, r.nome, r.curso);
}

static void atualizar(int id, const char *nome, const char *curso)
{
    int64_t offset;
    Registro r;

    if (!btree_buscar(&indice, id, &offset))
    {
        printf("Registro nao encontrado.\n");
        return;
    }

    if (!dados_ler(&dados, offset, &r) || !r.ativo)
    {
        printf("Registro removido ou invalido.\n");
        return;
    }

    snprintf(r.nome, sizeof(r.nome), "%s", nome);
    snprintf(r.curso, sizeof(r.curso), "%s", curso);

    if (dados_atualizar(&dados, offset, &r))
        printf("Registro atualizado.\n");
    else
        printf("Erro ao atualizar o registro.\n");
}

static void remover(int id)
{
    int64_t offset;
    Registro r;

    if (!btree_buscar(&indice, id, &offset))
    {
        printf("Registro nao encontrado.\n");
        return;
    }

    if (!dados_ler(&dados, offset, &r) || !r.ativo)
    {
        printf("Registro removido ou invalido.\n");
        return;
    }

    if (!btree_remover(&indice, id))
    {
        printf("Erro ao remover a chave do indice.\n");
        return;
    }

    if (!dados_marcar_removido(&dados, offset))
    {
        printf("A chave saiu do indice, mas houve erro ao marcar o registro.\n");
        return;
    }

    printf("Registro removido.\n");
}

bool dados_atualizar(ArquivoDados *dados, int64_t offset, const Registro *r)
{
    if (dados == NULL || dados->arquivo == NULL || r == NULL)
        return false;

    if (fseek(dados->arquivo, (long)offset, SEEK_SET) != 0)
        return false;

    if (fwrite(r, sizeof(Registro), 1, dados->arquivo) != 1)
        return false;

    fflush(dados->arquivo);

    return true;
}

int main(void)
{
    char linha[300];
    char comando[30];
    char nome[100];
    char curso[100];
    int id;

    if (!abrir_banco())
        return EXIT_FAILURE;

    printf("Mini Banco de Dados - Arvore B\n");
    mostrar_ajuda();

    while (1)
    {
        printf("> ");
        if (fgets(linha, sizeof(linha), stdin) == NULL)
            break;

        /* Descarta o restante se a linha for maior que o vetor. */
        if (strchr(linha, '\n') == NULL && !feof(stdin))
        {
            int c;
            while ((c = getchar()) != '\n' && c != EOF)
            {
            }
        }

        if (sscanf(linha, "%29s", comando) != 1)
            continue;

        if (strcmp(comando, "CREATE") == 0)
        {
            criar_banco();
        }
        else if (strcmp(comando, "INSERT") == 0)
        {
            if (sscanf(linha, "INSERT %d \"%59[^\"]\" \"%39[^\"]\"", &id, nome, curso) == 3)
                inserir(id, nome, curso);
            else
                printf("Use: INSERT id \"nome\" \"curso\"\n");
        }
        else if (strcmp(comando, "SELECT") == 0)
        {
            if (sscanf(linha, "SELECT %d", &id) == 1)
                selecionar(id);
            else
                printf("Use: SELECT id\n");
        }
        else if (strcmp(comando, "UPDATE") == 0)
        {
            if (sscanf(linha, "UPDATE %d \"%59[^\"]\" \"%39[^\"]\"", &id, nome, curso) == 3)
                atualizar(id, nome, curso);
            else
                printf("Use: UPDATE id \"nome\" \"curso\"\n");
        }
        else if (strcmp(comando, "DELETE") == 0)
        {
            if (sscanf(linha, "DELETE %d", &id) == 1)
                remover(id);
            else
                printf("Use: DELETE id\n");
        }
        else if (strcmp(comando, "LIST") == 0)
        {
            dados_listar(&dados);
        }
        else if (strcmp(comando, "SHOW") == 0)
        {
            if (sscanf(linha, "SHOW %29s", comando) == 1 && strcmp(comando, "INDEX") == 0)
                btree_imprimir(&indice);
            else
                printf("Use: SHOW INDEX\n");
        }
        else if (strcmp(comando, "HELP") == 0)
        {
            mostrar_ajuda();
        }
        else if (strcmp(comando, "EXIT") == 0)
        {
            break;
        }
        else
        {
            printf("Comando desconhecido. Digite HELP para ver os comandos.\n");
        }
    }

    fechar_banco();
    return 0;
}
