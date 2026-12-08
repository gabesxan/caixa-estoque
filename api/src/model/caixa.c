/* caixa.c — coordena o pagamento entre carrinho, estoque e históricos.
 * Primeiro valida e aloca; só então altera o estado. Assim um erro não
 * deixa uma compra com baixa parcial ou sem registro de venda. */
#include <limits.h>
#include <stddef.h>
#include "caixa.h"

/* Finaliza os itens do carrinho com a forma/valor recebidos; registra nos
 * históricos e devolve a venda emprestada por venda_criada em sucesso.
 * Retorna o erro correspondente antes de qualquer alteração nos modelos. */
Resultado caixa_finalizar(Carrinho *carrinho, PilhaVendas *vendas,
                          FilaMovimentos *movimentos, FormaPagamento forma,
                          int recebido_centavos, const Venda **venda_criada)
{
    if (venda_criada == NULL) {
        return RES_INVALIDO;
    }
    *venda_criada = NULL; /* Em falha não devolvemos um endereço antigo. */

    /* 1. Não existe compra sem itens. */
    if (carrinho_vazio(carrinho)) {
        return RES_CARRINHO_VAZIO;
    }
    /* A regra do +18 vale para QUALQUER forma: fica no model, não no controller. */
    if (carrinho_pendente_atendente(carrinho)) {
        return RES_AGUARDANDO_ATENDENTE;
    }

    /* 2. Revalida TODOS os produtos antes de baixar o primeiro deles.
     * Uma saída manual pode ter reduzido o estoque desde a inclusão. */
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (item->quantidade > item->produto->quantidade) {
            return RES_SEM_ESTOQUE;
        }
    }

    /* Recalcula em long long porque preços podem mudar no estoque.
     * Overflow de int com sinal é comportamento indefinido em C;
     * a consulta saturada do carrinho não serve para autorizar pagamento. */
    long long total = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        total += (long long)item->quantidade * item->produto->preco_centavos;
        if (total > INT_MAX) {
            return RES_INVALIDO;
        }
    }

    /* 3. Cartão e pix pagam o total; só dinheiro precisa de valor recebido. */
    if (forma != PAGAMENTO_DINHEIRO && forma != PAGAMENTO_CARTAO && forma != PAGAMENTO_PIX) {
        return RES_INVALIDO;
    }
    if (forma == PAGAMENTO_DINHEIRO && recebido_centavos < total) {
        return RES_PAGAMENTO_INSUFICIENTE;
    }
    if (vendas->proximo_id == INT_MAX) {
        return RES_INVALIDO; /* Reserva espaço para incrementar o próximo id. */
    }

    /* 4. A cópia aloca toda a memória ANTES de modificar o estoque. */
    Venda *venda = venda_criar(vendas->proximo_id, carrinho, forma, recebido_centavos);
    if (venda == NULL) {
        return RES_SEM_MEMORIA;
    }
    for (ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        /* Os ponteiros chegam aos próprios nós do estoque. O servidor de
         * uma thread garante que a validação acima continua válida aqui. */
        item->produto->quantidade -= item->quantidade;
        fila_registrar(movimentos, MOV_VENDA, item->produto, item->quantidade);
    }
    pilha_empilhar(vendas, venda); /* A pilha assume posse da cópia. */
    carrinho_esvaziar(carrinho); /* Libera itens, preserva produtos. */
    *venda_criada = venda; /* O chamador só consulta: a dona é a pilha. */
    return RES_OK;
}
