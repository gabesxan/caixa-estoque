/* test_memoria.c — provoca malloc retornando NULL de forma determinística.
 * Verifica que o caixa não faz baixas parciais se qualquer alocação falhar. */
#include <stdio.h>
#include <stdlib.h>
#include "model/caixa.h"
#include "model/pagamento.h"

static int alocacoes_antes_falha = -1;
static int verificacoes;

/* Avalia uma condição; falha encerra o teste mostrando expressão e linha. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Recebe bytes; -1 libera alocações, 0 falha, n deixa n alocações passarem.
 * calloc é real e pode ser liberado com free, sem recursão na macro malloc. */
void *alocacao_teste(size_t tamanho)
{
    if (alocacoes_antes_falha == 0) {
        return NULL;
    }
    if (alocacoes_antes_falha > 0) {
        --alocacoes_antes_falha;
    }
    return calloc(1, tamanho);
}

/* Exercita as alocações de produto, item e venda; devolve sucesso ao sistema. */
int main(void)
{
    alocacoes_antes_falha = 0;
    CONFERE(produto_criar("A1", "Cafe", 250, 10, 2) == NULL);
    alocacoes_antes_falha = -1;
    Produto *produto = produto_criar("A1", "Cafe", 250, 10, 2);
    CONFERE(produto != NULL);
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);
    alocacoes_antes_falha = 0;
    CONFERE(carrinho_adicionar(&carrinho, produto, 2) == RES_SEM_MEMORIA);
    CONFERE(carrinho_vazio(&carrinho) && produto->quantidade == 10);
    alocacoes_antes_falha = -1;
    CONFERE(carrinho_adicionar(&carrinho, produto, 2) == RES_OK);
    for (int falha = 0; falha < 2; ++falha) {
        alocacoes_antes_falha = falha;
        CONFERE(venda_criar(1, &carrinho, PAGAMENTO_DINHEIRO, 1000) == NULL);
        CONFERE(carrinho_total_unidades(&carrinho) == 2 && produto->quantidade == 10);
    }
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    pilha_iniciar(&vendas);
    fila_iniciar(&movimentos);
    const Venda *criada = NULL;
    for (int falha = 0; falha < 2; ++falha) {
        alocacoes_antes_falha = falha;
        CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                                PAGAMENTO_DINHEIRO, 1000, &criada) == RES_SEM_MEMORIA);
        CONFERE(criada == NULL && vendas.topo == NULL && vendas.proximo_id == 1);
        CONFERE(vendas.tamanho == 0 && movimentos.quantidade == 0);
        CONFERE(carrinho_total_unidades(&carrinho) == 2 && produto->quantidade == 10);
    }
    for (int falha = 0; falha < 2; ++falha) {
        Pagamento pagamento;
        pagamento_iniciar(&pagamento);
        CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_OK);
        alocacoes_antes_falha = falha;
        CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &criada) == RES_SEM_MEMORIA);
        CONFERE(pagamento.estado == PAGAMENTO_RECUSADO && criada == NULL);
        CONFERE(vendas.tamanho == 0 && produto->quantidade == 10 && carrinho_total_unidades(&carrinho) == 2);
    }
    alocacoes_antes_falha = -1;
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 1000, &criada) == RES_OK);
    CONFERE(criada == vendas.topo && produto->quantidade == 8);
    CONFERE(carrinho_vazio(&carrinho) && movimentos.quantidade == 1);
    pilha_liberar(&vendas);
    free(produto); /* O nó nunca pertenceu a uma lista de estoque. */
    printf("Falhas de memoria: %d verificacoes passaram.\n", verificacoes);
    return EXIT_SUCCESS;
}
