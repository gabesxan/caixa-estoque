/* controller_caixa.h — ações HTTP para o carrinho e histórico de vendas. */
#ifndef CONTROLLER_CAIXA_H
#define CONTROLLER_CAIXA_H
#include "contexto.h"
/* Assinatura comum Acao permite guardar estas funções na tabela de rotas. */

/* GET /api/carrinho: serializa o carrinho atual em JSON (200). */
void carrinho_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/carrinho/itens: lê "codigo" e "quantidade" (opcional, padrão 1),
 * busca no estoque e adiciona ponteiro ao carrinho. Responde 200 ou erro. */
void carrinho_incluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* PUT /api/carrinho/itens/:codigo: altera a quantidade do item (0 remove).
 * Bloqueado com 409 se houver pagamento pendente. */
void carrinho_editar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* DELETE /api/carrinho/itens/:codigo: remove o item do carrinho (produto fica
 * no estoque), registra MOV_ITEM_REMOVIDO e salva. Responde 200 ou 404/409. */
void carrinho_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* DELETE /api/carrinho: esvazia o carrinho sem baixar estoque, encerra chamado
 * de atendente, registra MOV_CANCELAMENTO e salva. Responde 200 ou 409. */
void carrinho_cancelar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/carrinho/pagamento: em dinheiro finaliza imediatamente (201);
 * em cartão/Pix abre espera de simulação (202). Erros: 400/402/409/500. */
void carrinho_pagar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* GET /api/vendas: lista até as 20 vendas mais recentes da pilha + total (200). */
void vendas_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);
#endif
