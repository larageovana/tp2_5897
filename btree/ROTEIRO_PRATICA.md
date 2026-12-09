# Roteiro da Aula Prática — Árvore B

## 1. Entender a persistência

Localize `PaginaB`, `CabecalhoIndice` e `Promocao`.

Perguntas:

- O que significa `filhos[i]`?
- Onde fica armazenado o número da raiz?
- Como `btree_ler_pagina()` encontra uma página em `indice.dat`?
- Por que a promoção devolve uma `nova_pagina_direita`?

## 2. Busca

Implemente:

```text
encontrar_posicao()
btree_buscar()
```

## 3. Inserção sem overflow

Implemente:

```text
inserir_na_pagina_sem_overflow()
```

Lembre:

```text
n chaves -> n + 1 filhos
```

Quando uma chave promovida entra na posição `i`, a nova página direita entra em:

```text
filhos[i + 1]
```

## 4. Split

Implemente `dividir_e_inserir()`.

Para `m = 2`:

```text
[k0 | k1 | k2 | k3 | k4]
          ↓
[k0 | k1]   k2   [k3 | k4]
```

Reutilize a página original como esquerda e aloque uma nova página à direita.

## 5. Inserção recursiva

Fluxo esperado:

```text
descer
  ↓
inserir
  ↓
receber eventual promoção
  ↓
inserir promoção no pai
  ↓
propagar novo split se necessário
```

## 6. Split da raiz

Se a antiga raiz promove uma chave, crie nova raiz:

```text
chave[0] = promovida
filho[0] = raiz antiga
filho[1] = nova página direita
```

## Sequência sugerida

```text
10, 20, 30, 40, 50
```

A inserção de `50` deve provocar split da raiz.

Depois teste:

```text
60, 70, 80, 90
```

Use a opção **Exibir Árvore B** para acompanhar as páginas.
