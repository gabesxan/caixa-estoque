/* controller_atendente.h — CONTROLLER das rotas do atendente (simulação, sem login). */
#ifndef CONTROLLER_ATENDENTE_H
#define CONTROLLER_ATENDENTE_H
#include "contexto.h"
/* Ações com a assinatura comum da tabela de rotas; escrevem na resposta recebida. */
void atendente_chamar(Contexto *, const Requisicao *, Resposta *, const char *);
void atendente_liberar(Contexto *, const Requisicao *, Resposta *, const char *);
#endif
