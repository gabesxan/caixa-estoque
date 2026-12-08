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

/* Converte "dinheiro" | "cartao" | "pix" para o enum FormaPagamento.
 * Parâmetros: texto e forma (parâmetro de saída).
 * Retorno: RES_OK ou RES_INVALIDO (NULL ou texto desconhecido; *forma não muda). */
Resultado forma_pagamento_de_texto(const char *texto, FormaPagamento *forma);

/* Converte o enum em literal estático ("dinheiro", "cartao", "pix" ou
 * "desconhecida" se fora do enum). Não liberar o ponteiro devolvido. */
const char *forma_pagamento_texto(FormaPagamento forma);

/* Cria uma Venda alocada com malloc COPIANDO os itens do carrinho para um
 * vetor dinâmico próprio. No cartão e no Pix, recebido_centavos é ignorado
 * e gravado igual ao total (troco 0). Custo O(k) (k = itens no carrinho).
 * Retorno: Venda * alocada ou NULL se faltar memória (sem vazar).
 * Posse: quem chamou é dono até entregar a venda a pilha_empilhar. */
Venda *venda_criar(int id, const Carrinho *carrinho, FormaPagamento forma,
                   int recebido_centavos);

/* Inicializa a pilha vazia (topo = NULL, tamanho = 0, proximo_id = 1).
 * Parâmetro: pilha (memória do chamador). Sem retorno. Custo O(1). */
void pilha_iniciar(PilhaVendas *pilha);

/* PUSH: empilha "venda" no topo, assumindo posse dela e de seu vetor itens.
 * Incrementa tamanho e proximo_id. Sem retorno. Custo O(1). */
void pilha_empilhar(PilhaVendas *pilha, Venda *venda);

/* PEEK: consulta a venda mais recente sem remover. Custo O(1).
 * Parâmetro: pilha. Retorno: ponteiro emprestado (pilha continua dona) ou NULL. */
const Venda *pilha_topo(const PilhaVendas *pilha);

/* Soma total_centavos de todas as vendas da pilha em centavos. Custo O(n).
 * Parâmetro: pilha. Retorno: total vendido em long long. */
long long pilha_total_vendido(const PilhaVendas *pilha);

/* Libera o vetor itens e o nó de cada Venda com free e reinicia a pilha.
 * Parâmetro: pilha. Sem retorno. Custo O(n). */
void pilha_liberar(PilhaVendas *pilha);

/* Troco em cédulas e moedas pelo algoritmo GULOSO: sempre usa a maior
 * cédula possível. Preenche o parâmetro de saída quantidades[i] para cada
 * VALORES_TROCO[i] (troco negativo é tratado como 0). Sem retorno. Custo O(1).
 * Valores em centavos: 20000, 10000, 5000, 2000, 1000, 500, 200, 100,
 * 50, 25, 10, 5, 1. */
#define QTD_VALORES_TROCO 13
extern const int VALORES_TROCO[QTD_VALORES_TROCO];
void troco_decompor(int troco_centavos, int quantidades[QTD_VALORES_TROCO]);

#endif /* VENDA_H */
