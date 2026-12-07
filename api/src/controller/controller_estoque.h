/* controller_estoque.h — ações que traduzem HTTP para estoque e VIEW. */
#ifndef CONTROLLER_ESTOQUE_H
#define CONTROLLER_ESTOQUE_H
#include "contexto.h"
/* Ações com assinatura uniforme para a tabela de ponteiros do roteador. */
void produtos_listar(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_obter(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_cadastrar(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_editar(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_excluir(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_receber(Contexto *, const Requisicao *, Resposta *, const char *);
void produto_retirar(Contexto *, const Requisicao *, Resposta *, const char *);
void movimentos_listar(Contexto *, const Requisicao *, Resposta *, const char *);
void resumo_obter(Contexto *, const Requisicao *, Resposta *, const char *);
#endif
