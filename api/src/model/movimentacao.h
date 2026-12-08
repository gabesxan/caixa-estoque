/*
 * movimentacao.h — MODEL do registro de movimentações do estoque.
 *
 * Estrutura de dados: FILA CIRCULAR em vetor de tamanho fixo.
 * Guarda só as últimas CAPACIDADE_MOVIMENTOS movimentações. Quando enche,
 * a mais antiga é descartada para dar lugar à nova.
 *
 *   indices:  0    1    2    3    4
 *   vetor:  [ E ][ F ][ B ][ C ][ D ]     inicio = 2, quantidade = 5
 *                       ^ mais antiga
 *   A próxima posição livre é (inicio + quantidade) % CAPACIDADE.
 */
#ifndef MOVIMENTACAO_H
#define MOVIMENTACAO_H

#include <time.h>
#include "produto.h"

#define CAPACIDADE_MOVIMENTOS 50

typedef enum {
    MOV_CADASTRO,
    MOV_ENTRADA,
    MOV_SAIDA,
    MOV_VENDA,
    MOV_REMOCAO,
    MOV_CANCELAMENTO,
    MOV_ITEM_REMOVIDO,
    MOV_PAGAMENTO_RECUSADO,
    MOV_PAGAMENTO_DESISTIDO,
    MOV_ATENDENTE_CHAMADO,   /* cliente chamou atendente (ajuda ou idade)   */
    MOV_ATENDENTE_LIBERADO   /* atendente liberou os itens +18 do carrinho;
                              * quantidade = unidades +18 liberadas         */
} TipoMovimento;

/* Último valor do enum: o log em disco (historico.c) recusa tipos maiores.
 * Ao criar um tipo novo, acrescente NO FIM e atualize esta constante, para
 * que os números já gravados no log continuem com o mesmo significado. */
#define MOV_ULTIMO_TIPO MOV_ATENDENTE_LIBERADO

typedef struct {
    TipoMovimento tipo;
    char codigo[TAM_CODIGO];
    char nome[TAM_NOME];
    int quantidade;
    time_t data;
} Movimento;

typedef struct {
    Movimento itens[CAPACIDADE_MOVIMENTOS];
    int inicio;       /* posição da movimentação mais antiga */
    int quantidade;   /* quantas posições estão ocupadas     */
} FilaMovimentos;

void fila_iniciar(FilaMovimentos *fila);

/* Enfileira cópia pronta, preservando a data recuperada do disco. */
void fila_adicionar(FilaMovimentos *fila, const Movimento *movimento);

/* Enfileira no fim; se a fila estiver cheia, descarta a mais antiga. */
void fila_registrar(FilaMovimentos *fila, TipoMovimento tipo,
                    const Produto *produto, int quantidade);

/* Devolve a i-ésima movimentação, contando da MAIS RECENTE (i = 0).
 * NULL se i estiver fora do intervalo. */
const Movimento *fila_obter_recente(const FilaMovimentos *fila, int i);

const char *tipo_movimento_texto(TipoMovimento tipo);

#endif /* MOVIMENTACAO_H */
