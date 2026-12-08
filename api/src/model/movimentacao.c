/* movimentacao.c — fila circular com as últimas 50 alterações de estoque.
 * O vetor guarda cópias: remover um produto não invalida o histórico. */
#include <stddef.h>
#include <string.h>
#include "movimentacao.h"

/* Inicializa índices da fila recebida; posições vazias não são lidas, sem retorno. */
void fila_iniciar(FilaMovimentos *fila)
{
    fila->inicio = 0;
    fila->quantidade = 0;
}

/* Copia produto, tipo e quantidade para o fim da fila; sem retorno.
 * Ao encher, sobrescreve o registro mais antigo e avança o início. */
void fila_registrar(FilaMovimentos *fila, TipoMovimento tipo,
                    const Produto *produto, int quantidade)
{
    Movimento movimento = {tipo, "", "", quantidade, time(NULL)};
    strcpy(movimento.codigo, produto->codigo);
    strcpy(movimento.nome, produto->nome);
    fila_adicionar(fila, &movimento);
}

/* Enfileira cópia recebida, preservando data; sem retorno, descarta a mais antiga ao encher. */
void fila_adicionar(FilaMovimentos *fila, const Movimento *novo)
{
    int posicao = (fila->inicio + fila->quantidade) % CAPACIDADE_MOVIMENTOS;
    Movimento *movimento = &fila->itens[posicao]; /* Endereço dentro do vetor fixo. */
    *movimento = *novo;
    if (fila->quantidade == CAPACIDADE_MOVIMENTOS) {
        fila->inicio = (fila->inicio + 1) % CAPACIDADE_MOVIMENTOS;
    } else {
        ++fila->quantidade;
    }
}

/* Consulta índice contado do mais recente; devolve registro emprestado ou NULL. */
const Movimento *fila_obter_recente(const FilaMovimentos *fila, int i)
{
    if (i < 0 || i >= fila->quantidade) {
        return NULL;
    }
    int posicao = (fila->inicio + fila->quantidade - 1 - i) % CAPACIDADE_MOVIMENTOS;
    return &fila->itens[posicao];
}

/* Converte tipo recebido em texto; enum inválido devolve "desconhecido". */
const char *tipo_movimento_texto(TipoMovimento tipo)
{
    switch (tipo) {
    case MOV_CADASTRO: return "cadastro";
    case MOV_ENTRADA: return "entrada";
    case MOV_SAIDA: return "saida";
    case MOV_VENDA: return "venda";
    case MOV_REMOCAO: return "remocao";
    case MOV_CANCELAMENTO: return "cancelamento";
    case MOV_PAGAMENTO_RECUSADO: return "pagamento_recusado";
    case MOV_PAGAMENTO_DESISTIDO: return "pagamento_desistido";
    case MOV_ITEM_REMOVIDO: return "item_removido";
    case MOV_ATENDENTE_CHAMADO: return "atendente_chamado";
    case MOV_ATENDENTE_LIBERADO: return "atendente_liberado";
    default: return "desconhecido";
    }
}
