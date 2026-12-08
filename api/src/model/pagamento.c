/* pagamento.c — MODEL da máquina de estados de demonstração.
 * Nenhuma transição conversa com banco/maquininha. Aprovar significa apenas
 * executar a regra local caixa_finalizar; recusar/desistir não baixam estoque. */
#include <limits.h>
#include <stddef.h>
#include "pagamento.h"

/* Inicializa o pagamento recebido em NENHUM, zerando total/tentativas; sem retorno. */
void pagamento_iniciar(Pagamento *pagamento)
{
    *pagamento = (Pagamento){PAGAMENTO_NENHUM, PAGAMENTO_DINHEIRO, 0, 0};
}

/* Consulta estado recebido; devolve o erro de trava somente enquanto PENDENTE. */
Resultado pagamento_permitir_edicao(const Pagamento *pagamento)
{
    return pagamento->estado == PAGAMENTO_PENDENTE ? RES_PAGAMENTO_PENDENTE : RES_OK;
}

/* Valida forma/carrinho e inicia ou repete tentativa; erro preserva o estado anterior. */
Resultado pagamento_solicitar(Pagamento *pagamento, const Carrinho *carrinho, FormaPagamento forma)
{
    if (pagamento->estado == PAGAMENTO_PENDENTE) return RES_PAGAMENTO_PENDENTE;
    if ((pagamento->estado != PAGAMENTO_NENHUM && pagamento->estado != PAGAMENTO_RECUSADO) ||
        (forma != PAGAMENTO_CARTAO && forma != PAGAMENTO_PIX) || pagamento->tentativas == INT_MAX) return RES_INVALIDO;
    if (carrinho_vazio(carrinho)) return RES_CARRINHO_VAZIO;
    /* Nem começa a cobrar no cartão/pix se ainda falta conferir a idade. */
    if (carrinho_pendente_atendente(carrinho)) return RES_AGUARDANDO_ATENDENTE;
    long long total = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (item->quantidade > item->produto->quantidade) return RES_SEM_ESTOQUE;
        total += (long long)item->quantidade * item->produto->preco_centavos;
        if (total > INT_MAX) return RES_INVALIDO;
    }
    pagamento->forma = forma;
    pagamento->total_centavos = (int)total;
    ++pagamento->tentativas;
    pagamento->estado = PAGAMENTO_PENDENTE;
    return RES_OK;
}

/* Transforma PENDENTE em RECUSADO; devolve erro se a transição não é permitida. */
Resultado pagamento_recusar(Pagamento *pagamento)
{
    if (pagamento->estado != PAGAMENTO_PENDENTE) return RES_SEM_PAGAMENTO_PENDENTE;
    pagamento->estado = PAGAMENTO_RECUSADO;
    return RES_OK;
}

/* Aprova PENDENTE usando os modelos recebidos; devolve a venda emprestada da pilha.
 * caixa_finalizar reconfere estoque/total e só altera após validar/alocar.
 * Em qualquer falha dessa regra, a máquina fica RECUSADO e permite correção. */
Resultado pagamento_aprovar(Pagamento *pagamento, Carrinho *carrinho,
                            PilhaVendas *vendas, FilaMovimentos *movimentos,
                            const Venda **venda_criada)
{
    /* venda_criada (const Venda **) é parâmetro de saída: zera antes de repassar a caixa_finalizar. */
    if (venda_criada != NULL) *venda_criada = NULL;
    if (pagamento->estado != PAGAMENTO_PENDENTE) return RES_SEM_PAGAMENTO_PENDENTE;
    Resultado resultado = caixa_finalizar(carrinho, vendas, movimentos, pagamento->forma,
                                          pagamento->total_centavos, venda_criada);
    if (resultado == RES_OK) pagamento_iniciar(pagamento);
    else pagamento->estado = PAGAMENTO_RECUSADO;
    return resultado;
}

/* Desiste do pagamento recebido; não recebe/não modifica estoque ou carrinho. */
void pagamento_desistir(Pagamento *pagamento)
{
    pagamento_iniciar(pagamento);
}
