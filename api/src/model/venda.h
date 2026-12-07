/*
 * venda.h — MODEL das vendas finalizadas.
 *
 * Estruturas de dados:
 *  - Cada Venda guarda um VETOR DINÂMICO de ItemVenda (malloc de n itens).
 *    Aqui o item é uma CÓPIA (não ponteiro): o histórico não pode mudar
 *    se o preço ou o nome do produto mudarem depois.
 *  - O histórico é uma PILHA (LIFO) encadeada: a última venda fica no topo,
 *    que é justamente a ordem em que a tela mostra ("mais recentes primeiro").
 *
 *   PilhaVendas.topo -> [venda #3] -> [venda #2] -> [venda #1] -> NULL
 */
#ifndef VENDA_H
#define VENDA_H

#include <time.h>
#include "carrinho.h"

typedef enum {
    PAGAMENTO_DINHEIRO,
    PAGAMENTO_CARTAO,
    PAGAMENTO_PIX
} FormaPagamento;

typedef struct {
    char codigo[TAM_CODIGO];
    char nome[TAM_NOME];
    int preco_centavos;   /* preço no momento da venda */
    int quantidade;
} ItemVenda;

typedef struct Venda {
    int id;                    /* número sequencial da venda          */
    time_t data;               /* momento do pagamento                */
    ItemVenda *itens;          /* vetor dinâmico com qtd_itens posições */
    int qtd_itens;
    int total_centavos;
    FormaPagamento forma;
    int recebido_centavos;     /* no cartão e no pix é igual ao total */
    int troco_centavos;
    struct Venda *abaixo;      /* venda anterior na pilha             */
} Venda;

typedef struct {
    Venda *topo;               /* venda mais recente, NULL se vazia   */
    int tamanho;
    int proximo_id;            /* começa em 1                         */
} PilhaVendas;

/* Converte "dinheiro" | "cartao" | "pix" para o enum. */
Resultado forma_pagamento_de_texto(const char *texto, FormaPagamento *forma);
const char *forma_pagamento_texto(FormaPagamento forma);

/* Cria a venda COPIANDO os itens do carrinho. NULL se faltar memória. */
Venda *venda_criar(int id, const Carrinho *carrinho, FormaPagamento forma,
                   int recebido_centavos);

void pilha_iniciar(PilhaVendas *pilha);
void pilha_empilhar(PilhaVendas *pilha, Venda *venda);   /* push */
const Venda *pilha_topo(const PilhaVendas *pilha);        /* peek */
long long pilha_total_vendido(const PilhaVendas *pilha);
void pilha_liberar(PilhaVendas *pilha);

/* Troco em cédulas e moedas pelo algoritmo GULOSO: sempre usa a maior
 * cédula possível. Preenche quantidades[i] para cada VALORES_TROCO[i].
 * Valores em centavos: 20000, 10000, 5000, 2000, 1000, 500, 200, 100,
 * 50, 25, 10, 5, 1. */
#define QTD_VALORES_TROCO 13
extern const int VALORES_TROCO[QTD_VALORES_TROCO];
void troco_decompor(int troco_centavos, int quantidades[QTD_VALORES_TROCO]);

#endif /* VENDA_H */
