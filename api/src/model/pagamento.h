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

/* Zera o pagamento recebido para NENHUM; sem alocações ou retorno. */
void pagamento_iniciar(Pagamento *pagamento);
/* Retorna PAGAMENTO_PENDENTE se o carrinho estiver travado, senão OK. */
Resultado pagamento_permitir_edicao(const Pagamento *pagamento);
/* Solicita cartão/Pix com carrinho válido (sem +18 pendente); retorna erro
 * sem alterar estado. */
Resultado pagamento_solicitar(Pagamento *pagamento, const Carrinho *carrinho, FormaPagamento forma);
/* Só PENDENTE pode ser recusado; devolve SEM_PAGAMENTO_PENDENTE nos demais. */
Resultado pagamento_recusar(Pagamento *pagamento);
/* Aprova somente PENDENTE usando caixa_finalizar; falha deixa RECUSADO. */
Resultado pagamento_aprovar(Pagamento *pagamento, Carrinho *carrinho,
                            PilhaVendas *vendas, FilaMovimentos *movimentos,
                            const Venda **venda_criada);
/* Desiste inclusive se já NENHUM (idempotente); não altera o carrinho. */
void pagamento_desistir(Pagamento *pagamento);
#endif
