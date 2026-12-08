/* controller_pagamento.h — CONTROLLER das rotas da maquininha/Pix simulados. */
#ifndef CONTROLLER_PAGAMENTO_H
#define CONTROLLER_PAGAMENTO_H
#include "contexto.h"
/* Ações de assinatura comum à tabela de rotas; escrevem na resposta recebida. */
void pagamento_obter(Contexto *, const Requisicao *, Resposta *, const char *);
void pagamento_simular(Contexto *, const Requisicao *, Resposta *, const char *);
void pagamento_cancelar(Contexto *, const Requisicao *, Resposta *, const char *);
#endif
