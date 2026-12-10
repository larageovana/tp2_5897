# Mini Banco de Dados com Árvore B

Projeto desenvolvido em linguagem C para a disciplina de **Algoritmos e Estruturas de Dados II**, como parte do Trabalho Prático 2. A aplicação implementa um mini banco de dados com armazenamento persistente em arquivos binários e utiliza uma **Árvore B como estrutura de indexação** para localizar registros pelo ID.

## 1. Objetivo do projeto

O objetivo é desenvolver um sistema capaz de inserir, consultar, atualizar, remover e listar registros de alunos, utilizando uma Árvore B para organizar e localizar as chaves de maneira eficiente.

Cada registro possui três informações principais:

- **ID:** identificador inteiro e chave utilizada na indexação;
- **Nome:** nome do aluno;
- **Curso:** curso ao qual o aluno pertence.

O sistema separa o armazenamento dos registros e o armazenamento do índice. Dessa forma, a Árvore B mantém as chaves e os offsets dos registros, enquanto o arquivo de dados armazena as informações completas.

## 2. Tecnologias utilizadas

- Linguagem C;
- GCC (GNU Compiler Collection);
- Make (quando disponível no projeto);
- Arquivos binários para armazenamento persistente;
- Árvore B para indexação dos registros.

## 3. Organização do projeto

A estrutura geral dos arquivos está organizada da seguinte maneira:

```text
btree/
├── include/
│   ├── banco.h
│   └── btree.h
├── src/
│   ├── banco.c
│   ├── btree.c
│   └── main.c
├── data/
│   ├── dados.dat
│   └── indice.dat
├── Makefile
└── README.md
```

### Descrição dos módulos

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Interface de comandos e integração das operações do banco. |
| `banco.c` | Gerenciamento dos registros no arquivo de dados. |
| `banco.h` | Definição das estruturas e funções de armazenamento. |
| `btree.c` | Implementação das operações da Árvore B. |
| `btree.h` | Definição das estruturas e funções da Árvore B. |

## 4. Compilação

É necessário possuir um compilador GCC instalado. Caso o projeto disponibilize o Makefile, a compilação pode ser realizada com:

```bash
make
```

Para executar o programa:

```bash
./mini_banco
```

No Windows, utilizando MinGW ou ambiente equivalente, o executável poderá ser iniciado pelo terminal:

```bash
mini_banco.exe
```

Caso seja necessário compilar diretamente, considerando a organização de diretórios apresentada:
Obs.: caso necessário, entre na pasta btree

```bash
make clean && make && ./mini_banco
.\mini_banco.exe
```

```bash
mingw32-make clean && mingw32-make && mini_banco.exe
.\mini_banco.exe
```

```bash
cd btree
gcc -std=c11 -Wall -Wextra -Iinclude src/main.c src/banco.c src/btree.c -o mini_banco.exe
.\mini_banco.exe
```

A compilação direta deve ser ajustada caso os arquivos estejam organizados em diretórios diferentes.

## 5. Execução e comandos disponíveis

O programa recebe comandos pelo terminal, processando uma operação por linha.

| Comando | Sintaxe | Descrição |
|---|---|---|
| CREATE | `CREATE` | Cria ou reinicializa o banco de dados. |
| INSERT | `INSERT id "nome" "curso"` | Insere um novo registro. |
| SELECT | `SELECT id` | Consulta um registro pelo ID. |
| UPDATE | `UPDATE id "nome" "curso"` | Atualiza nome e curso de um registro. |
| DELETE | `DELETE id` | Remove a chave do índice e marca o registro como inativo. |
| LIST | `LIST` | Lista os registros ativos. |
| SHOW INDEX | `SHOW INDEX` | Exibe a estrutura da Árvore B. |
| HELP | `HELP` | Apresenta os comandos disponíveis. |
| EXIT | `EXIT` | Fecha os arquivos e encerra o programa. |

**Importante:** os nomes e cursos devem ser informados entre aspas quando utilizados nos comandos INSERT e UPDATE, especialmente quando contêm espaços.

### Exemplo de utilização

```text
CREATE
INSERT 10 "Ana Silva" "Computacao"
INSERT 20 "Pedro Lima" "Fisica"
SELECT 10
UPDATE 10 "Ana Souza" "Engenharia"
SELECT 10
DELETE 20
LIST
SHOW INDEX
EXIT
```

**Atenção:** o comando `CREATE` reinicializa o banco e apaga os registros anteriormente armazenados. Para preservar os dados existentes, basta iniciar o programa e utilizar os comandos sem executar CREATE.

## 6. Estrutura da Árvore B

A implementação utiliza uma Árvore B de ordem 2, configurada com:

- Máximo de 4 chaves por página;
- Máximo de 5 referências a páginas filhas;
- Referências aos filhos representadas por números inteiros;
- Associação entre cada chave e seu respectivo offset no arquivo de dados.

Cada página possui:

- Quantidade de chaves armazenadas;
- Vetor de chaves;
- Vetor de offsets;
- Vetor de referências aos filhos;
- Indicador de página folha.

As chaves e os offsets correspondentes são mantidos nas mesmas posições dos respectivos vetores, garantindo que cada ID continue associado ao registro correto.

### 6.1 Inserção

A inserção localiza a página apropriada e posiciona a nova chave de forma ordenada.

Quando uma página ultrapassa sua capacidade, ocorre o **overflow**, exigindo uma divisão (*split*). A chave mediana é promovida para a página pai, enquanto as demais chaves são distribuídas entre as páginas resultantes.

Se a divisão atingir a raiz, uma nova raiz é criada.

### 6.2 Busca

A busca começa pela página raiz e compara o ID procurado com as chaves armazenadas.

Quando encontra a chave, recupera o offset correspondente. Caso contrário, identifica o intervalo adequado e continua a busca pela página filha correspondente.

O offset permite acessar diretamente o registro no arquivo de dados, evitando uma varredura sequencial de todos os registros.

### 6.3 Remoção

A remoção retira a chave da Árvore B e marca o registro correspondente como inativo no arquivo de dados.

Quando a remoção provoca *underflow*, a estrutura pode ser ajustada por meio de:

- **Redistribuição:** transferência de uma chave entre páginas irmãs, com atualização da chave separadora no pai.
- **Concatenação:** união de páginas quando não existe possibilidade de redistribuição.

Se a raiz ficar vazia, a estrutura é atualizada para utilizar seu único filho como nova raiz ou para representar uma árvore vazia.

## 7. Armazenamento e persistência

O sistema utiliza dois arquivos binários principais:

| Arquivo | Conteúdo |
|---|---|
| `data/dados.dat` | Registros completos dos alunos. |
| `data/indice.dat` | Cabeçalho e páginas da Árvore B. |

O arquivo de dados armazena os registros, enquanto o índice mantém as chaves e os offsets necessários para localizar cada registro.

As páginas do índice são identificadas por números inteiros. Para acessar uma página, o programa calcula sua posição no arquivo e utiliza operações como `fseek()`, `fread()` e `fwrite()`.

O cabeçalho do índice armazena informações importantes, incluindo:

- Número da página raiz;
- Número da próxima página disponível.

Ao encerrar o programa com `EXIT`, os arquivos são fechados e o cabeçalho do índice é salvo.

Quando o programa é iniciado novamente, os arquivos existentes são abertos e o cabeçalho é recuperado, permitindo continuar utilizando a árvore sem reconstruí-la a partir dos registros.

**Observação:** a implementação não possui um sistema completo de transações ou recuperação contra falhas abruptas durante gravações.

## 8. Testes

Os testes devem verificar tanto as operações comuns quanto os casos que modificam a estrutura da Árvore B.

Os principais cenários considerados são:

| Teste | Operação | Comportamento verificado |
|---|---|---|
| T1 | Inserção de poucas chaves | Inserção sem overflow e manutenção da ordenação. |
| T2 | Inserções até exceder a capacidade | Overflow, split e promoção. |
| T3 | Inserções ordenadas | Divisão da raiz e criação de uma nova raiz. |
| T4 | Inserção de ID duplicado | Bloqueio de chave duplicada. |
| T5 | SELECT de ID existente | Recuperação do registro pelo offset. |
| T6 | SELECT de ID inexistente | Identificação de registro não encontrado. |
| T7 | UPDATE de registro existente | Atualização dos campos sem alteração do ID. |
| T8 | DELETE em ordem variada | Redistribuição entre páginas irmãs. |
| T9 | DELETE em ordem variada | Concatenação e tratamento de underflow. |
| T10 | Encerrar e reabrir o programa | Persistência dos dados e do índice. |
| T11 | Inserir e remover um conjunto completo | Propagação de underflow e redução da raiz. |

Os testes podem ser realizados por meio dos comandos do terminal, utilizando `SHOW INDEX` para acompanhar as alterações na estrutura da árvore.

Os resultados apresentados no relatório devem corresponder às execuções efetivamente realizadas na versão final do programa.

## 9. Limitações e possíveis melhorias

Apesar de implementar as operações principais de um mini banco de dados com Árvore B, existem melhorias possíveis:

- Implementação de logs de operações e recuperação após falhas;
- Verificação de integridade dos arquivos durante a abertura;
- Compactação do arquivo de dados para remover registros inativos;
- Ampliação dos testes automatizados;
- Melhorias no tratamento de erros de entrada e saída;
- Implementação de mecanismos de backup e recuperação.

## 10. Considerações finais

O projeto aplica conceitos de estruturas de dados, organização de arquivos e armazenamento persistente em uma aplicação desenvolvida em C.

A utilização da Árvore B permite realizar buscas indexadas por ID, enquanto os arquivos binários mantêm os registros e a estrutura do índice entre diferentes execuções.

O desenvolvimento envolve a implementação de operações de inserção, busca, atualização e remoção, além do tratamento de overflow, underflow, divisão, redistribuição, concatenação e atualização da raiz.

A implementação corresponde à versão com **Árvore B tradicional**. A extensão para Árvore B+ e consultas por intervalo não faz parte das funcionalidades descritas neste README.

---

**Trabalho Prático 2 — Mini Banco de Dados com Árvore B**

Disciplina: Algoritmos e Estruturas de Dados II  
Instituição: Universidade Federal de Viçosa — Campus Florestal  
Ano: 2026
