/* test_modelos.c — testes dos contratos públicos, sem biblioteca externa.
 * Cada cenário cria seus dados e libera os nós que possui ao terminar. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/caixa.h"

static int verificacoes;

/* CONFERE avalia a expressão uma vez; em falha mostra arquivo e linha.
 * do/while permite usar a macro como uma instrução normal, com ';'. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Cria um produto de teste pelo código; devolve um nó pertencente ao chamador. */
static Produto *criar(const char *codigo)
{
    Produto *produto = produto_criar(codigo, "Cafe", 250, 10, 2);
    CONFERE(produto != NULL);
    return produto;
}

/* Verifica validação e alterações; não recebe parâmetros nem devolve valor. */
static void testar_produto(void)
{
    char codigo_longo[TAM_CODIGO + 1];
    char nome_longo[TAM_NOME + 1];
    memset(codigo_longo, 'A', sizeof codigo_longo - 1);
    codigo_longo[sizeof codigo_longo - 1] = '\0';
    memset(nome_longo, 'B', sizeof nome_longo - 1);
    nome_longo[sizeof nome_longo - 1] = '\0';
    CONFERE(produto_validar("A1", "Cafe", 1, 0, 0) == RES_OK);
    CONFERE(produto_validar(NULL, "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A-1", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("Á1", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar(codigo_longo, "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", nome_longo, 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", NULL, 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe;leite", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe\nleite", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 0, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", PRECO_MAXIMO + 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, -1, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, QUANTIDADE_MAXIMA + 1, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, 0, -1) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, 0, QUANTIDADE_MAXIMA + 1) == RES_INVALIDO);
    CONFERE(produto_validar("Az09", "Café", PRECO_MAXIMO,
                            QUANTIDADE_MAXIMA, QUANTIDADE_MAXIMA) == RES_OK);
    Produto *produto = criar("A1");
    CONFERE(produto_atualizar(produto, "Novo cafe", 300, 4) == RES_OK);
    CONFERE(strcmp(produto->codigo, "A1") == 0 && produto->quantidade == 10);
    CONFERE(produto_atualizar(produto, "invalido;", 1, 0) == RES_INVALIDO);
    CONFERE(strcmp(produto->nome, "Novo cafe") == 0 && produto->preco_centavos == 300);
    CONFERE(produto_entrada(produto, 5) == RES_OK && produto->quantidade == 15);
    CONFERE(produto_entrada(produto, 0) == RES_INVALIDO);
    CONFERE(produto_entrada(produto, INT_MAX) == RES_INVALIDO);
    CONFERE(produto_saida(produto, 16) == RES_SEM_ESTOQUE && produto->quantidade == 15);
    CONFERE(produto_saida(produto, -1) == RES_INVALIDO);
    CONFERE(produto_saida(produto, 11) == RES_OK && produto_estoque_baixo(produto));
    CONFERE(produto_saida(produto, 4) == RES_OK && produto->quantidade == 0);
    free(produto); /* O nó ainda não foi entregue a uma lista. */
}

/* Exercita lista ordenada e filtros; sem parâmetros ou retorno. */
static void testar_estoque(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);
    CONFERE(estoque.inicio == NULL && estoque.tamanho == 0);
    Produto *meio = criar("B2");
    Produto *fim = criar("C3");
    Produto *inicio = criar("A1");
    CONFERE(estoque_inserir(&estoque, meio) == RES_OK);
    CONFERE(estoque_inserir(&estoque, inicio) == RES_OK);
    CONFERE(estoque_inserir(&estoque, fim) == RES_OK);
    CONFERE(estoque.inicio == inicio && inicio->proximo == meio && meio->proximo == fim);
    CONFERE(fim->proximo == NULL && estoque.tamanho == 3);
    Produto *duplicado = criar("B2");
    CONFERE(estoque_inserir(&estoque, duplicado) == RES_DUPLICADO);
    CONFERE(duplicado->proximo == NULL && estoque.tamanho == 3);
    free(duplicado); /* Inserção recusada: o chamador continua dono. */
    CONFERE(estoque_buscar(&estoque, "B2") == meio);
    CONFERE(estoque_buscar(&estoque, "A0") == NULL);
    CONFERE(estoque_buscar(&estoque, "Z9") == NULL);
    CONFERE(filtro_todos(meio, NULL));
    CONFERE(filtro_busca(meio, "cAf"));
    CONFERE(filtro_busca(meio, "b2"));
    CONFERE(filtro_busca(meio, "") && filtro_busca(meio, NULL));
    CONFERE(!filtro_busca(meio, "cafeteria"));
    CONFERE(!filtro_estoque_baixo(meio, NULL));
    CONFERE(estoque_valor_total(&estoque) == 7500 && estoque_contar_baixo(&estoque) == 0);
    meio->quantidade = 2;
    CONFERE(filtro_estoque_baixo(meio, NULL) && estoque_contar_baixo(&estoque) == 1);
    CONFERE(estoque_remover(&estoque, "B2") == RES_OK && inicio->proximo == fim);
    CONFERE(estoque_remover(&estoque, "A1") == RES_OK && estoque.inicio == fim);
    CONFERE(estoque_remover(&estoque, "C3") == RES_OK && estoque.inicio == NULL);
    CONFERE(estoque_remover(&estoque, "C3") == RES_NAO_ENCONTRADO);
    CONFERE(estoque.tamanho == 0);
    CONFERE(estoque_inserir(&estoque, criar("D4")) == RES_OK);
    estoque_liberar(&estoque);
    CONFERE(estoque.inicio == NULL && estoque.tamanho == 0);
    estoque_liberar(&estoque); /* Liberar a lista vazia também é válido. */
}

/* Executa os cenários e devolve sucesso ao sistema operacional. */
int main(void)
{
    testar_produto();
    testar_estoque();
    printf("Modelos: %d verificacoes passaram.\n", verificacoes);
    return EXIT_SUCCESS;
}
