/* controller_pagamento.h — CONTROLLER das rotas da maquininha/Pix simulados. */
#ifndef CONTROLLER_PAGAMENTO_H
#define CONTROLLER_PAGAMENTO_H
#include "contexto.h"
/* Ações de assinatura comum Acao para a tabela de rotas; escrevem JSON na resposta. */

/* GET /api/pagamento: devolve o estado atual da máquina de pagamento (200). */
void pagamento_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/pagamento/simular: lê "resultado" (aprovado|recusado) enquanto
 * PENDENTE; aprovado finaliza e responde 201 com a venda, recusado responde 200. */
void pagamento_simular(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* DELETE /api/pagamento: desiste do pagamento pendente/recusado preservando o
 * carrinho, registra MOV_PAGAMENTO_DESISTIDO e responde 200. */
void pagamento_cancelar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);
#endif
