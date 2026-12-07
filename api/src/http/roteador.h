/* roteador.h — despacho MVC usando uma tabela de ponteiros para função. */
#ifndef ROTEADOR_H
#define ROTEADOR_H
#include "controller/contexto.h"

/* Toda ação recebe os mesmos argumentos; parametro é o :codigo decodificado. */
typedef void (*Acao)(Contexto *, const Requisicao *, Resposta *, const char *parametro);
/* Procura método/padrão e chama a ação; escreve 404 se nenhuma combinar. */
void roteador_atender(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta);
#endif
