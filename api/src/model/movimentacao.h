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
    MOV_ATENDENTE_LIBERADO,  /* atendente liberou os itens +18 do carrinho;
                              * quantidade = unidades +18 liberadas         */
    MOV_INVENTARIO           /* ajuste de inventário: quantidade = diferença
                              * COM SINAL (contagem - saldo anterior)       */
} TipoMovimento;

/* Por que a movimentação aconteceu. NENHUM = o tipo não tem motivo.
 * Cada operação aceita só alguns (veja motivo_vale_para_saida/_inventario).
 * Novos motivos entram no FIM: o log grava o TEXTO, não o número. */
typedef enum {
    MOTIVO_NENHUM,
    MOTIVO_AVARIA,               /* saída e inventário */
    MOTIVO_VENCIMENTO,           /* saída              */
    MOTIVO_USO_INTERNO,          /* saída              */
    MOTIVO_OUTRO,                /* saída e inventário */
    MOTIVO_ERRO_CONTAGEM,        /* inventário         */
    MOTIVO_PERDA_NAO_REGISTRADA, /* inventário         */
    MOTIVO_AJUDA,                /* chamado de atendente */
    MOTIVO_IDADE                 /* chamado de atendente (+18) */
} MotivoMovimento;

#define TAM_OBSERVACAO 101 /* 100 bytes + '\0' */

/* Último valor do enum: o log em disco (historico.c) recusa tipos maiores.
 * Ao criar um tipo novo, acrescente NO FIM e atualize esta constante, para
 * que os números já gravados no log continuem com o mesmo significado. */
#define MOV_ULTIMO_TIPO MOV_INVENTARIO

typedef struct {
    TipoMovimento tipo;
    char codigo[TAM_CODIGO];
    char nome[TAM_NOME];
    int quantidade;            /* negativa só em MOV_INVENTARIO          */
    time_t data;
    MotivoMovimento motivo;    /* MOTIVO_NENHUM quando não se aplica      */
    char observacao[TAM_OBSERVACAO]; /* "" = não informada              */
    int saldo_anterior;        /* só em MOV_INVENTARIO (senão 0)          */
    int saldo_novo;            /* só em MOV_INVENTARIO (senão 0)          */
} Movimento;

typedef struct {
    Movimento itens[CAPACIDADE_MOVIMENTOS];
    int inicio;       /* posição da movimentação mais antiga */
    int quantidade;   /* quantas posições estão ocupadas     */
} FilaMovimentos;

void fila_iniciar(FilaMovimentos *fila);

/* Monta um movimento com código/nome do produto (ou vazios se NULL),
 * sem motivo, sem observação e saldos 0. Devolve a struct por VALOR:
 * é uma cópia, então quem chama pode completar os campos à vontade. */
Movimento movimento_criar(TipoMovimento tipo, const Produto *produto,
                          int quantidade, time_t data);

/* Enfileira cópia pronta, preservando a data recuperada do disco. */
void fila_adicionar(FilaMovimentos *fila, const Movimento *movimento);

/* Enfileira no fim; se a fila estiver cheia, descarta a mais antiga. */
void fila_registrar(FilaMovimentos *fila, TipoMovimento tipo,
                    const Produto *produto, int quantidade);

/* Devolve a i-ésima movimentação, contando da MAIS RECENTE (i = 0).
 * NULL se i estiver fora do intervalo. */
const Movimento *fila_obter_recente(const FilaMovimentos *fila, int i);

const char *tipo_movimento_texto(TipoMovimento tipo);

/* Texto do motivo ("avaria", "erro_contagem"...); NULL para MOTIVO_NENHUM. */
const char *motivo_texto(MotivoMovimento motivo);

/* Converte texto em motivo. Desconhecido: RES_INVALIDO e *motivo não muda. */
Resultado motivo_de_texto(const char *texto, MotivoMovimento *motivo);

/* 1 se o motivo é aceito na saída manual: avaria, vencimento, uso_interno, outro. */
int motivo_vale_para_saida(MotivoMovimento motivo);

/* 1 se o motivo é aceito no inventário: erro_contagem, perda_nao_registrada,
 * avaria, outro. */
int motivo_vale_para_inventario(MotivoMovimento motivo);

/* Observação opcional: até 100 bytes, sem ';' (separador do log) e sem
 * quebra de linha (uma linha por evento). "" é válida. RES_OK ou RES_INVALIDO. */
Resultado observacao_validar(const char *observacao);

#endif /* MOVIMENTACAO_H */
