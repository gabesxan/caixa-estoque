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

/* Passo 1. Lê "codigo:contagem,..." (1 a 100 itens, contagem de 0 a
 * QUANTIDADE_MAXIMA, sem código repetido) e preenche "inventario".
 * Retorno: RES_OK; RES_INVALIDO (formato, limite, repetido);
 * RES_NAO_ENCONTRADO (código que não existe); RES_SEM_MEMORIA.
 * Em erro, inventario fica vazio (itens = NULL) e NADA no estoque muda. */
Resultado inventario_preparar(Inventario *inventario, Estoque *estoque,
                              const char *contagens);

/* Diferença COM SINAL do item: contagem - saldo_anterior. */
int inventario_diferenca(const ItemInventario *item);

/* Quantos itens têm diferença diferente de 0 (vão gerar movimento). */
int inventario_ajustes(const Inventario *inventario);

/* Passo 2. Grava a contagem como nova quantidade de cada produto. */
void inventario_aplicar(Inventario *inventario);

/* Libera o vetor (os produtos continuam no estoque) e deixa vazio. */
void inventario_liberar(Inventario *inventario);

#endif /* INVENTARIO_H */
