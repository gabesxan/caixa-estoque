/* test_pagamento.c — transições válidas/ilegais e falha de estoque na aprovação. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "model/pagamento.h"

static int verificacoes;
/* Avalia uma vez e mostra linha/expressão em falha; não depende de NDEBUG. */
#define CONFERE(e) do { ++verificacoes; if (!(e)) { fprintf(stderr,"linha %d: %s\n",__LINE__,#e); exit(1); } } while (0)

/* Monta um carrinho, percorre a máquina e libera tudo; devolve status ao sistema. */
int main(void)
{
    Pagamento pagamento;
    Carrinho carrinho;
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    pagamento_iniciar(&pagamento);
    carrinho_iniciar(&carrinho);
    pilha_iniciar(&vendas);
    fila_iniciar(&movimentos);
    const Venda *venda = NULL;
    CONFERE(pagamento.estado == PAGAMENTO_NENHUM && pagamento.tentativas == 0);
    CONFERE(pagamento_permitir_edicao(&pagamento) == RES_OK);
    CONFERE(pagamento_recusar(&pagamento) == RES_SEM_PAGAMENTO_PENDENTE);
    CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &venda) == RES_SEM_PAGAMENTO_PENDENTE);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_CARRINHO_VAZIO);
    Produto *produto = produto_criar("7891000100103", "Cafe", 250, 10, 2);
    CONFERE(produto != NULL);
    CONFERE(carrinho_adicionar(&carrinho, produto, 2) == RES_OK);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_DINHEIRO) == RES_INVALIDO);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_OK);
    CONFERE(pagamento.estado == PAGAMENTO_PENDENTE && pagamento.total_centavos == 500 && pagamento.tentativas == 1);
    CONFERE(produto->quantidade == 10 && vendas.tamanho == 0);
    CONFERE(pagamento_permitir_edicao(&pagamento) == RES_PAGAMENTO_PENDENTE);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_CARTAO) == RES_PAGAMENTO_PENDENTE);
    CONFERE(pagamento_recusar(&pagamento) == RES_OK && pagamento.estado == PAGAMENTO_RECUSADO);
    CONFERE(pagamento_permitir_edicao(&pagamento) == RES_OK);
    CONFERE(pagamento_recusar(&pagamento) == RES_SEM_PAGAMENTO_PENDENTE);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_CARTAO) == RES_OK);
    CONFERE(pagamento.tentativas == 2 && pagamento.forma == PAGAMENTO_CARTAO);
    produto->quantidade = 1; /* A loja alterou estoque enquanto o pagamento esperava. */
    CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &venda) == RES_SEM_ESTOQUE);
    CONFERE(pagamento.estado == PAGAMENTO_RECUSADO && venda == NULL && vendas.tamanho == 0);
    CONFERE(carrinho_total_unidades(&carrinho) == 2 && produto->quantidade == 1);
    produto->quantidade = 10;
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_OK);
    CONFERE(pagamento.tentativas == 3);
    CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &venda) == RES_OK);
    CONFERE(venda == vendas.topo && venda->forma == PAGAMENTO_PIX && venda->total_centavos == 500);
    CONFERE(pagamento.estado == PAGAMENTO_NENHUM && pagamento.tentativas == 0);
    CONFERE(carrinho_vazio(&carrinho) && produto->quantidade == 8);
    CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &venda) == RES_SEM_PAGAMENTO_PENDENTE);
    CONFERE(carrinho_adicionar(&carrinho, produto, 1) == RES_OK);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_CARTAO) == RES_OK);
    pagamento_desistir(&pagamento);
    CONFERE(pagamento.estado == PAGAMENTO_NENHUM && carrinho_total_unidades(&carrinho) == 1);
    pagamento_desistir(&pagamento);
    CONFERE(pagamento.estado == PAGAMENTO_NENHUM);
    pagamento.tentativas = INT_MAX;
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_INVALIDO);
    pagamento_iniciar(&pagamento);
    carrinho_esvaziar(&carrinho);
    pilha_liberar(&vendas);
    free(produto);
    printf("Pagamento: %d verificacoes passaram.\n", verificacoes);
    return 0;
}
