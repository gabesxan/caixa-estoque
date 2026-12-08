/* test_carrinho_posicao.c — inserir e remover itens em QUALQUER posição.
 *
 * Cobre carrinho_inserir_em (início, meio, fim, posição inválida, produto
 * repetido, sem estoque) e carrinho_remover_em (início, meio, fim,
 * posição inválida). Posições contam a partir de 0, como em vetor. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/carrinho.h"

static int verificacoes;
/* Avalia uma vez e mostra linha/expressão em falha; não depende de NDEBUG. */
#define CONFERE(e) do { ++verificacoes; if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Monta uma string com os códigos na ordem da lista, ex.: "A,B,C". */
static const char *ordem(const Carrinho *carrinho)
{
    static char texto[128];
    texto[0] = '\0';
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (texto[0] != '\0') strcat(texto, ",");
        strcat(texto, item->produto->codigo);
    }
    return texto;
}

int main(void)
{
    Produto *a = produto_criar("A", "Arroz", 100, 10, 1);
    Produto *b = produto_criar("B", "Banana", 200, 10, 1);
    Produto *c = produto_criar("C", "Cafe", 300, 10, 1);
    Produto *d = produto_criar("D", "Doce", 400, 10, 1);
    Produto *e = produto_criar("E", "Ervilha", 500, 2, 1);
    CONFERE(a && b && c && d && e);
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);

    /* Carrinho vazio: só a posição 0 é válida. */
    CONFERE(carrinho_contar_itens(&carrinho) == 0);
    CONFERE(carrinho_inserir_em(&carrinho, b, 1, 1) == RES_INVALIDO);
    CONFERE(carrinho_inserir_em(&carrinho, b, 1, -1) == RES_INVALIDO);
    CONFERE(carrinho_inserir_em(&carrinho, b, 1, 0) == RES_OK);
    CONFERE(strcmp(ordem(&carrinho), "B") == 0);

    /* Início (0), fim (n) e meio. */
    CONFERE(carrinho_inserir_em(&carrinho, a, 2, 0) == RES_OK);      /* A,B     */
    CONFERE(carrinho_inserir_em(&carrinho, d, 1, 2) == RES_OK);      /* A,B,D   */
    CONFERE(carrinho_inserir_em(&carrinho, c, 3, 2) == RES_OK);      /* A,B,C,D */
    CONFERE(strcmp(ordem(&carrinho), "A,B,C,D") == 0);
    CONFERE(carrinho_contar_itens(&carrinho) == 4);
    CONFERE(carrinho_buscar(&carrinho, "C")->quantidade == 3);
    CONFERE(carrinho_buscar(&carrinho, "C")->liberado == 0);
    CONFERE(carrinho_total_centavos(&carrinho) == 2 * 100 + 200 + 3 * 300 + 400);

    /* Posição maior que n, quantidade inválida, sem estoque e repetido:
     * tudo recusado sem mudar a lista. */
    CONFERE(carrinho_inserir_em(&carrinho, e, 1, 5) == RES_INVALIDO);
    CONFERE(carrinho_inserir_em(&carrinho, e, 0, 1) == RES_INVALIDO);
    CONFERE(carrinho_inserir_em(&carrinho, e, 3, 1) == RES_SEM_ESTOQUE);
    CONFERE(carrinho_inserir_em(&carrinho, a, 1, 1) == RES_DUPLICADO);
    CONFERE(carrinho_inserir_em(&carrinho, NULL, 1, 1) == RES_INVALIDO);
    CONFERE(strcmp(ordem(&carrinho), "A,B,C,D") == 0);

    /* carrinho_adicionar continua inserindo no fim e somando repetidos. */
    CONFERE(carrinho_adicionar(&carrinho, e, 1) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, a, 1) == RES_OK);
    CONFERE(strcmp(ordem(&carrinho), "A,B,C,D,E") == 0);
    CONFERE(carrinho_buscar(&carrinho, "A")->quantidade == 3);

    /* Remover por posição: inválidas primeiro, depois meio, início e fim. */
    CONFERE(carrinho_remover_em(&carrinho, 5) == RES_INVALIDO);
    CONFERE(carrinho_remover_em(&carrinho, -1) == RES_INVALIDO);
    CONFERE(carrinho_remover_em(&carrinho, 2) == RES_OK);            /* tira C  */
    CONFERE(strcmp(ordem(&carrinho), "A,B,D,E") == 0);
    CONFERE(carrinho_remover_em(&carrinho, 0) == RES_OK);            /* tira A  */
    CONFERE(strcmp(ordem(&carrinho), "B,D,E") == 0);
    CONFERE(carrinho_remover_em(&carrinho, 2) == RES_OK);            /* tira E  */
    CONFERE(strcmp(ordem(&carrinho), "B,D") == 0);
    CONFERE(carrinho_contar_itens(&carrinho) == 2);

    /* Removido pode voltar em outra posição. */
    CONFERE(carrinho_inserir_em(&carrinho, a, 1, 1) == RES_OK);
    CONFERE(strcmp(ordem(&carrinho), "B,A,D") == 0);

    carrinho_esvaziar(&carrinho);
    CONFERE(carrinho_remover_em(&carrinho, 0) == RES_INVALIDO);
    CONFERE(a->quantidade == 10 && e->quantidade == 2); /* estoque intacto */
    free(a); free(b); free(c); free(d); free(e);
    printf("test_carrinho_posicao: OK (%d verificações)\n", verificacoes);
    return 0;
}
