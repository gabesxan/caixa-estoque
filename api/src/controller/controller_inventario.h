/* controller_inventario.h — CONTROLLER do inventário (E1). */
#ifndef CONTROLLER_INVENTARIO_H
#define CONTROLLER_INVENTARIO_H
#include "contexto.h"
/* Ação com a assinatura comum da tabela de rotas; escreve na resposta recebida. */
void inventario_registrar(Contexto *, const Requisicao *, Resposta *, const char *);
#endif
