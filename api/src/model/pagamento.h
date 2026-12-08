/* pagamento.h — MODEL: máquina de estados da simulação, sem banco ou Pix real.
 *
 * NENHUM  --solicitar cartão/pix--> PENDENTE --aprovar--> NENHUM (venda)
 * RECUSADO --tentar novamente----> PENDENTE --recusar--> RECUSADO
 * PENDENTE/RECUSADO --desistir--> NENHUM (itens permanecem no carrinho)
 * Falha em caixa_finalizar durante aprovação também leva a RECUSADO.
 * Só PENDENTE trava alterações; o estado não é persistido entre reinícios. */
#ifndef PAGAMENTO_H
#define PAGAMENTO_H
#include "caixa.h"

typedef enum {
    PAGAMENTO_NENHUM,
    PAGAMENTO_PENDENTE,
    PAGAMENTO_RECUSADO
} EstadoPagamento;

typedef struct {
    EstadoPagamento estado;
    FormaPagamento forma;
    int total_centavos; /* Total na solicitação, sem baixar estoque. */
    int tentativas;     /* Soma nas novas solicitações; zera ao aprovar/desistir. */
} Pagamento;

/* Zera o pagamento recebido para PAGAMENTO_NENHUM (total e tentativas = 0).
 * Parâmetro: pagamento (memória do chamador). Sem alocações nem retorno. */
void pagamento_iniciar(Pagamento *pagamento);

/* Confere se o carrinho pode ser editado agora.
 * Parâmetro: pagamento. Retorno: RES_PAGAMENTO_PENDENTE se travado, senão RES_OK. */
Resultado pagamento_permitir_edicao(const Pagamento *pagamento);

/* Inicia (ou repete após RECUSADO) uma solicitação de cartão ou Pix,
 * validando carrinho não vazio, ausência de +18 pendente, estoque e total.
 * Parâmetros: pagamento, carrinho e forma (PAGAMENTO_CARTAO ou PAGAMENTO_PIX).
 * Retorno: RES_OK, RES_PAGAMENTO_PENDENTE, RES_INVALIDO, RES_CARRINHO_VAZIO,
 *   RES_AGUARDANDO_ATENDENTE ou RES_SEM_ESTOQUE (em erro o estado não muda). */
Resultado pagamento_solicitar(Pagamento *pagamento, const Carrinho *carrinho, FormaPagamento forma);

/* Muda PAGAMENTO_PENDENTE para PAGAMENTO_RECUSADO sem alterar o carrinho.
 * Parâmetro: pagamento. Retorno: RES_OK ou RES_SEM_PAGAMENTO_PENDENTE. */
Resultado pagamento_recusar(Pagamento *pagamento);

/* Aprova um pagamento PENDENTE delegando a caixa_finalizar. Em RES_OK volta
 * a PAGAMENTO_NENHUM; em qualquer falha de caixa_finalizar fica RECUSADO.
 * Parâmetros: pagamento, carrinho, vendas, movimentos e venda_criada (saída;
 *   ponteiro emprestado para a venda na pilha, ou NULL em erro).
 * Retorno: RES_OK, RES_SEM_PAGAMENTO_PENDENTE ou erro de caixa_finalizar. */
Resultado pagamento_aprovar(Pagamento *pagamento, Carrinho *carrinho,
                            PilhaVendas *vendas, FilaMovimentos *movimentos,
                            const Venda **venda_criada);

/* Desiste da cobrança (volta a PAGAMENTO_NENHUM), inclusive se já estava em
 * NENHUM (idempotente). Não altera o carrinho nem o estoque. Sem retorno. */
void pagamento_desistir(Pagamento *pagamento);
#endif
