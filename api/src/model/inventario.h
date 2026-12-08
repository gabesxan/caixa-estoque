/*
 * inventario.h — MODEL do inventário (E1): conferir o estoque físico.
 *
 * O cliente manda a contagem de vários produtos de uma vez, em texto:
 *     "7894900011517:30,7891000325858:12"
 *
 * Padrão "VALIDAR TUDO, DEPOIS APLICAR" (para não deixar meio inventário):
 *
 *   passo 1 — inventario_preparar: lê o texto, procura cada produto e guarda
 *             tudo num VETOR alocado com malloc. Se QUALQUER item falhar,
 *             libera o vetor e devolve o erro: o estoque não mudou nada.
 *   passo 2 — inventario_aplicar: só é chamado depois que tudo deu certo;
 *             percorre o vetor e troca as quantidades. Não falha.
 *
 *   itens (malloc)  [0]                  [1]                  [2]
 *                   produto ──► nó A1    produto ──► nó B2    produto ──► nó C3
 *                   contagem = 7         contagem = 5         contagem = 4
 *                   saldo_anterior = 10  saldo_anterior = 5   saldo_anterior = 0
 *                   diferença  -3        diferença 0          diferença +4
 *
 * Cada item guarda um PONTEIRO para o nó do estoque (como o carrinho): não
 * copia o produto, então aplicar altera o próprio nó da lista.
 */
#ifndef INVENTARIO_H
#define INVENTARIO_H

#include "produto.h"

#define INVENTARIO_MAXIMO_ITENS 100

typedef struct {
    Produto *produto;     /* nó do estoque (emprestado, não liberamos) */
    int contagem;         /* quantidade contada na prateleira          */
    int saldo_anterior;   /* quantidade do sistema antes do ajuste     */
} ItemInventario;

typedef struct {
    ItemInventario *itens; /* vetor com malloc; NULL quando vazio      */
    int quantidade;        /* quantos itens o vetor tem                */
} Inventario;

/* Passo 1. Lê "codigo:contagem,..." (1 a INVENTARIO_MAXIMO_ITENS itens,
 * contagem de 0 a QUANTIDADE_MAXIMA, sem código repetido) e aloca o vetor
 * dinamico "inventario->itens" com malloc.
 * Posse: em RES_OK, "inventario" é dono do vetor (libere com inventario_liberar);
 *   cada item guarda um ponteiro emprestado para o Produto do estoque.
 * Retorno: RES_OK; RES_INVALIDO (formato, limite, repetido);
 *   RES_NAO_ENCONTRADO (código que não existe); RES_SEM_MEMORIA.
 * Em erro, inventario fica vazio (itens = NULL) e NADA no estoque muda. */
Resultado inventario_preparar(Inventario *inventario, Estoque *estoque,
                              const char *contagens);

/* Diferença COM SINAL do item: contagem - saldo_anterior (negativa = faltou).
 * Parâmetro: item. Retorno: diferença em unidades. Custo O(1). */
int inventario_diferenca(const ItemInventario *item);

/* Conta quantos itens têm diferença diferente de 0 (vão gerar MOV_INVENTARIO).
 * Parâmetro: inventario. Retorno: quantidade de ajustes (>= 0). Custo O(n). */
int inventario_ajustes(const Inventario *inventario);

/* Passo 2. Grava a contagem como nova quantidade de cada produto apontado.
 * Não aloca e não falha (tudo já foi validado no passo 1). Sem retorno. Custo O(n). */
void inventario_aplicar(Inventario *inventario);

/* Libera o vetor dinâmico com free (os produtos continuam no estoque) e
 * zera itens/quantidade. Sem retorno. Custo O(1). */
void inventario_liberar(Inventario *inventario);

#endif /* INVENTARIO_H */
