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
    Movimento movimento = movimento_criar(tipo, produto, quantidade, time(NULL));
    fila_adicionar(fila, &movimento);
}

/* Preenche um movimento novo; produto NULL deixa código e nome vazios.
 * memset zera TODOS os campos (motivo NENHUM, observação "", saldos 0)
 * antes de copiar o que veio; assim nenhum campo fica com lixo. */
Movimento movimento_criar(TipoMovimento tipo, const Produto *produto,
                          int quantidade, time_t data)
{
    Movimento movimento;
    memset(&movimento, 0, sizeof movimento);
    movimento.tipo = tipo;
    movimento.quantidade = quantidade;
    movimento.data = data;
    movimento.motivo = MOTIVO_NENHUM;
    if (produto != NULL) {
        strcpy(movimento.codigo, produto->codigo); /* tamanhos iguais aos do Produto */
        strcpy(movimento.nome, produto->nome);
    }
    return movimento;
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
    case MOV_INVENTARIO: return "inventario";
    default: return "desconhecido";
    }
}

/* Tabela dos textos de motivo, na MESMA ordem do enum MotivoMovimento:
 * TEXTOS_MOTIVO[MOTIVO_AVARIA] é "avaria". NULL na posição de NENHUM. */
static const char *const TEXTOS_MOTIVO[] = {
    NULL, "avaria", "vencimento", "uso_interno", "outro",
    "erro_contagem", "perda_nao_registrada", "ajuda", "idade"
};
#define QTD_MOTIVOS (sizeof TEXTOS_MOTIVO / sizeof TEXTOS_MOTIVO[0])

/* Devolve o texto do motivo recebido; NULL para NENHUM ou valor fora do enum. */
const char *motivo_texto(MotivoMovimento motivo)
{
    if ((size_t)motivo >= QTD_MOTIVOS) return NULL;
    return TEXTOS_MOTIVO[motivo];
}

/* Procura o texto na tabela (pulando a posição 0, NENHUM). Retorno: RES_OK
 * com *motivo preenchido, ou RES_INVALIDO sem alterar *motivo. */
Resultado motivo_de_texto(const char *texto, MotivoMovimento *motivo)
{
    for (size_t i = 1; i < QTD_MOTIVOS; ++i) {
        if (strcmp(texto, TEXTOS_MOTIVO[i]) == 0) {
            *motivo = (MotivoMovimento)i;
            return RES_OK;
        }
    }
    return RES_INVALIDO;
}

/* Recebe um motivo; devolve 1 se a saída manual aceita esse motivo. */
int motivo_vale_para_saida(MotivoMovimento motivo)
{
    return motivo == MOTIVO_AVARIA || motivo == MOTIVO_VENCIMENTO ||
           motivo == MOTIVO_USO_INTERNO || motivo == MOTIVO_OUTRO;
}

/* Recebe um motivo; devolve 1 se o inventário aceita esse motivo. */
int motivo_vale_para_inventario(MotivoMovimento motivo)
{
    return motivo == MOTIVO_ERRO_CONTAGEM || motivo == MOTIVO_PERDA_NAO_REGISTRADA ||
           motivo == MOTIVO_AVARIA || motivo == MOTIVO_OUTRO;
}

/* Confere a observação: tamanho em BYTES (um acento em UTF-8 ocupa 2) e
 * ausência de ';', '\n' e '\r'. Devolve RES_OK ou RES_INVALIDO. */
Resultado observacao_validar(const char *observacao)
{
    if (strlen(observacao) >= TAM_OBSERVACAO) return RES_INVALIDO;
    if (strpbrk(observacao, ";\n\r") != NULL) return RES_INVALIDO;
    return RES_OK;
}
