/* controller_caixa.h — ações HTTP para o carrinho e histórico de vendas. */
#ifndef CONTROLLER_CAIXA_H
#define CONTROLLER_CAIXA_H
#include "contexto.h"
/* Assinatura comum permite guardar estas funções na tabela de rotas. */
void carrinho_obter(Contexto *, const Requisicao *, Resposta *, const char *);
void carrinho_incluir(Contexto *, const Requisicao *, Resposta *, const char *);
void carrinho_editar(Contexto *, const Requisicao *, Resposta *, const char *);
void carrinho_excluir(Contexto *, const Requisicao *, Resposta *, const char *);
void carrinho_cancelar(Contexto *, const Requisicao *, Resposta *, const char *);
void carrinho_pagar(Contexto *, const Requisicao *, Resposta *, const char *);
void vendas_listar(Contexto *, const Requisicao *, Resposta *, const char *);
#endif
