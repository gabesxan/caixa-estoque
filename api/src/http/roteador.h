/* roteador.h — despacho MVC usando uma tabela de ponteiros para função. */
#ifndef ROTEADOR_H
#define ROTEADOR_H
#include "controller/contexto.h"

/* Ponteiro para função de ação HTTP: toda ação recebe os mesmos argumentos;
 * "parametro" é o :codigo decodificado da URL (ou "" se a rota não tem). */
typedef void (*Acao)(Contexto *, const Requisicao *, Resposta *, const char *parametro);

/* Procura método e padrão na tabela de rotas e chama rota->acao(...);
 * responde 204 para OPTIONS, 400 para :codigo inválido e 404 se nenhuma
 * rota combinar. Anexa aviso de gravação em respostas 2xx quando gravacao_ok == 0. */
void roteador_atender(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta);
#endif
