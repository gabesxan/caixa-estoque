/* controller_fila.h — CONTROLLER da fila de clientes do caixa.
 *
 * Liga a FILA dinâmica do model (fila_clientes.h) à API HTTP, para a tela
 * React usar a mesma estrutura em C da demonstração no terminal. */
#ifndef CONTROLLER_FILA_H
#define CONTROLLER_FILA_H
#include "contexto.h"

/* GET /api/fila: 200 com {"atendendo":{nome,senha}|null,"fila":[...],"tamanho":n}. */
void fila_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/fila (campo "nome"): ENQUEUE no fim da fila. 201 com a fila;
 * 400 INVALIDO se o nome for vazio ou longo. */
void fila_entrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/fila/chamar: DEQUEUE do primeiro da fila para o caixa. 200 com
 * a fila; 409 FILA_VAZIA sem ninguém esperando; 409 CAIXA_OCUPADO se o
 * cliente atual ainda tem itens no carrinho ou pagamento pendente. */
void fila_chamar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

#endif /* CONTROLLER_FILA_H */
