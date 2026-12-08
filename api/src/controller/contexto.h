/* contexto.h — estado explícito passado entre controllers; sem globais. */
#ifndef CONTEXTO_H
#define CONTEXTO_H
#include "model/caixa.h"
#include "model/persistencia.h"
#include "model/historico.h"
#include "model/pagamento.h"
#include "model/fila_clientes.h"
#include "http/servidor.h"

typedef struct Contexto {
    Estoque estoque;
    Carrinho carrinho;
    Pagamento pagamento; /* Estado da simulação, sem recurso externo. */
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    Historico historico;
    int gravacao_ok;
    int caminhos_ok;
    const char *arquivo_csv; /* Emprestado de argv ou literal de main. */
    FilaClientes fila;   /* clientes esperando o caixa (FIFO, só em memória) */
    Cliente *atendido;   /* cliente no caixa, ou NULL. A posse passa da fila
                          * para cá em fila_clientes_chamar; o contexto libera. */
} Contexto;

/* Inicializa todas as estruturas do model como vazias e guarda o ponteiro
 * emprestado "arquivo_csv" (de argv ou literal em main; não é copiado nem
 * liberado pelo contexto). Sem retorno. */
void contexto_iniciar(Contexto *contexto, const char *arquivo_csv);

/* Grava vendas pendentes, estoque (CSV) e movimentos pendentes; em erro apenas
 * marca gravacao_ok = 0 e emite aviso em stderr, preservando a operação em memória. */
void contexto_salvar(Contexto *contexto);

/* Encerra o atendimento atual e já PUXA O PRÓXIMO: libera o Cliente
 * (cliente_liberar) e faz o dequeue do primeiro da fila para o caixa.
 * Se a fila estiver vazia, "atendido" fica NULL (caixa livre).
 * Chamado após venda aprovada, compra cancelada ou "chamar próximo". */
void contexto_encerrar_atendimento(Contexto *contexto);

/* Reserva espaço para "quantidade" eventos no histórico ANTES de alterar o estado.
 * Retorno: RES_OK, RES_INVALIDO (overflow) ou RES_SEM_MEMORIA. */
Resultado contexto_reservar_eventos(Contexto *contexto, size_t quantidade);

/* Cria um Movimento com data atual e registra na fila circular (visão dos últimos 50)
 * e no vetor pendente já reservado. "produto" pode ser NULL. Sem retorno. */
void contexto_registrar(Contexto *contexto, TipoMovimento tipo, const Produto *produto, int quantidade);

/* Registra movimento já montado (com motivo, observação ou saldos) na fila circular
 * e nas pendências do histórico. Sem retorno. */
void contexto_registrar_movimento(Contexto *contexto, const Movimento *movimento);

/* Copia todos os itens da venda para as pendências do log (inclusive vendas com
 * mais de 50 itens); a fila circular já foi preenchida por caixa_finalizar. Sem retorno. */
void contexto_registrar_venda(Contexto *contexto, const Venda *venda);

/* Libera toda a memória do contexto na ordem segura: histórico, carrinho
 * (que empresta ponteiros de produtos), pilha de vendas e, por último, estoque. */
void contexto_liberar(Contexto *contexto);

/* Ponteiro para função que diz se um motivo vale numa operação
 * (motivo_vale_para_saida ou motivo_vale_para_inventario). */
typedef int (*MotivoPermitido)(MotivoMovimento motivo);

/* Lê o campo "motivo" OBRIGATÓRIO do corpo e valida com o ponteiro de função
 * "permitido". Em sucesso escreve em "*saida" (parâmetro de saída).
 * Retorno: RES_OK ou RES_INVALIDO. */
Resultado campo_motivo(const char *corpo, MotivoPermitido permitido, MotivoMovimento *saida);

/* Lê "observacao" OPCIONAL do corpo para "saida" (ausente vira ""), até 100 bytes,
 * sem ';' nem quebra de linha. Retorno: RES_OK ou RES_INVALIDO. */
Resultado campo_observacao(const char *corpo, char saida[TAM_OBSERVACAO]);

/* Lê campo inteiro "nome" do corpo para "*saida" (saída). Se opcional == 1 e
 * ausente, grava "padrao" e devolve RES_OK. Retorno: RES_OK ou RES_INVALIDO. */
Resultado campo_inteiro(const char *corpo, const char *nome, int opcional, int padrao, int *saida);
#endif
