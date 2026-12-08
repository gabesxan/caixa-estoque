/*
 * caixa.h — MODEL com a regra de negócio "finalizar compra".
 *
 * Fica no model (e não no controller) porque mexe em várias estruturas
 * ao mesmo tempo: confere estoque, cria a venda, dá baixa nos produtos,
 * registra as movimentações e esvazia o carrinho. O controller só
 * traduz HTTP -> chamada desta função -> resposta.
 */
#ifndef CAIXA_H
#define CAIXA_H

#include "carrinho.h"
#include "venda.h"
#include "movimentacao.h"

/* Finaliza a compra validando tudo antes de alterar qualquer estrutura.
 * Passos:
 *  1. carrinho vazio?                       -> RES_CARRINHO_VAZIO
 *     item +18 não liberado?                -> RES_AGUARDANDO_ATENDENTE
 *  2. algum item maior que o estoque atual? -> RES_SEM_ESTOQUE
 *  3. total estoura int, forma inválida ou proximo_id == INT_MAX -> RES_INVALIDO
 *     dinheiro e recebido < total?          -> RES_PAGAMENTO_INSUFICIENTE
 *     (cartão e pix: recebido = total, troco 0)
 *  4. cria a venda (cópia), baixa o estoque, registra MOV_VENDA,
 *     empilha a venda e esvazia o carrinho.
 * Parâmetros: carrinho, vendas, movimentos, forma, recebido_centavos e
 *   venda_criada (saída obrigatória; em erro recebe NULL).
 * Posse: a pilha assume posse da Venda; *venda_criada é ponteiro emprestado.
 * Retorno: RES_OK ou um dos erros acima (também RES_SEM_MEMORIA). Custo O(k). */
Resultado caixa_finalizar(Carrinho *carrinho, PilhaVendas *vendas,
                          FilaMovimentos *movimentos, FormaPagamento forma,
                          int recebido_centavos, const Venda **venda_criada);

#endif /* CAIXA_H */
