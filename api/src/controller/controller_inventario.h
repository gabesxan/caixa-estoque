/* controller_inventario.h — CONTROLLER do inventário (E1). */
#ifndef CONTROLLER_INVENTARIO_H
#define CONTROLLER_INVENTARIO_H
#include "contexto.h"
/* POST /api/inventario: lê motivo, observacao e contagens ("codigo:qtd,..."),
 * valida toda a lista com inventario_preparar, aplica, registra MOV_INVENTARIO
 * só nos itens com diferença != 0, salva e libera o vetor temporário.
 * Responde 200 ou 400/404/409/500. */
void inventario_registrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);
#endif
