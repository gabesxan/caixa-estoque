/* controller_atendente.h — CONTROLLER das rotas do atendente (simulação, sem login). */
#ifndef CONTROLLER_ATENDENTE_H
#define CONTROLLER_ATENDENTE_H
#include "contexto.h"
/* Ações com a assinatura Acao da tabela de rotas; escrevem JSON na resposta. */

/* POST /api/atendente/chamar: lê "motivo" (ajuda|idade), abre chamado no
 * carrinho, registra MOV_ATENDENTE_CHAMADO e responde 200 (ou 400/500). */
void atendente_chamar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/atendente/liberar: libera todos os itens +18 atuais, encerra o
 * chamado, registra MOV_ATENDENTE_LIBERADO e responde 200 com o carrinho. */
void atendente_liberar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);
#endif
