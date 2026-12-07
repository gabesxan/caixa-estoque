/* test_custo.c — testes do custo de compra: média ponderada, entrada com custo,
 * validação de faixa e totais de custo x preço de venda. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/produto.h"

static int verificacoes;

/* CONFERE avalia a expressão uma vez; em falha mostra arquivo e linha. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Exemplos calculados à mão (ver produto.h): 3 un. a 1000 + 2 un. a 1501
 * dá 6002 / 5 = 1200,4 -> 1200. Mesmo resultado com outros números: 1 un. a
 * 100 + 1 un. a 101 dá 100,5 -> 101 (metade para cima). */
static void testar_media_ponderada(void)
{
    CONFERE(custo_medio_ponderado(3, 1000, 2, 1501) == 1200);
    CONFERE(custo_medio_ponderado(1, 100, 1, 101) == 101);
    /* 2 un. a 100 + 1 un. a 101: (200 + 101) / 3 = 100,33 -> 100 */
    CONFERE(custo_medio_ponderado(2, 100, 1, 101) == 100);
    /* Números grandes que estourariam int: 100000 un. a 1000000 + 100000 a 1000000. */
    CONFERE(custo_medio_ponderado(100000, 1000000, 100000, 1000000) == 1000000);
}

/* Custo anterior 0 (não informado): o novo custo é o da entrada. */
static void testar_custo_anterior_zero(void)
{
    CONFERE(custo_medio_ponderado(10, 0, 5, 700) == 700);
    /* Sem estoque antes: também vale o custo da entrada. */
    CONFERE(custo_medio_ponderado(0, 999, 5, 700) == 700);
}

/* Entrada sem custo informado (0): o custo médio não muda. */
static void testar_entrada_sem_custo(void)
{
    CONFERE(custo_medio_ponderado(10, 500, 5, 0) == 500);
    CONFERE(custo_medio_ponderado(10, 0, 5, 0) == 0);
}

/* produto_entrada_com_custo soma a quantidade E recalcula o custo médio. */
static void testar_produto_entrada_com_custo(void)
{
    Produto *produto = produto_criar("A1", "Cafe", 2000, 3, 1);
    CONFERE(produto != NULL);
    CONFERE(produto_definir_custo(produto, 1000) == RES_OK);

    CONFERE(produto_entrada_com_custo(produto, 2, 1501) == RES_OK);
    CONFERE(produto->quantidade == 5);
    CONFERE(produto->custo_centavos == 1200);

    /* Sem custo na entrada: quantidade sobe, custo fica. */
    CONFERE(produto_entrada_com_custo(produto, 5, 0) == RES_OK);
    CONFERE(produto->quantidade == 10);
    CONFERE(produto->custo_centavos == 1200);

    /* Quantidade inválida: nada muda (nem o custo). */
    CONFERE(produto_entrada_com_custo(produto, 0, 9999) == RES_INVALIDO);
    CONFERE(produto->custo_centavos == 1200);

    free(produto);
}

/* Custo fora da faixa é recusado; 0 e PRECO_MAXIMO são aceitos. */
static void testar_faixa_do_custo(void)
{
    CONFERE(produto_validar_custo(0) == RES_OK);
    CONFERE(produto_validar_custo(PRECO_MAXIMO) == RES_OK);
    CONFERE(produto_validar_custo(-1) == RES_INVALIDO);
    CONFERE(produto_validar_custo(PRECO_MAXIMO + 1) == RES_INVALIDO);

    Produto *produto = produto_criar("A1", "Cafe", 250, 1, 0);
    CONFERE(produto != NULL);
    CONFERE(produto->custo_centavos == 0);           /* começa sem custo */
    CONFERE(produto_definir_custo(produto, -5) == RES_INVALIDO);
    CONFERE(produto->custo_centavos == 0);           /* recusado: não mudou */
    CONFERE(produto_definir_custo(produto, 180) == RES_OK);
    CONFERE(produto->custo_centavos == 180);
    free(produto);
}

/* Totais: valor a custo só conta produtos com custo; sem custo é contado à parte. */
static void testar_totais_de_custo(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);

    Produto *com = produto_criar("A1", "Cafe", 250, 10, 2);     /* custo 100 */
    Produto *sem = produto_criar("B2", "Pao", 300, 5, 2);       /* sem custo */
    CONFERE(com != NULL && sem != NULL);
    CONFERE(produto_definir_custo(com, 100) == RES_OK);
    CONFERE(estoque_inserir(&estoque, com) == RES_OK);
    CONFERE(estoque_inserir(&estoque, sem) == RES_OK);

    /* Preço de venda: 250*10 + 300*5 = 4000. Custo: só 100*10 = 1000. */
    CONFERE(estoque_valor_total(&estoque) == 4000);
    CONFERE(estoque_valor_custo(&estoque) == 1000);
    CONFERE(estoque_contar_sem_custo(&estoque) == 1);

    estoque_liberar(&estoque);
}

int main(void)
{
    testar_media_ponderada();
    testar_custo_anterior_zero();
    testar_entrada_sem_custo();
    testar_produto_entrada_com_custo();
    testar_faixa_do_custo();
    testar_totais_de_custo();
    printf("Custo: %d verificações passaram\n", verificacoes);
    return 0;
}
