/* controller_estoque.h — ações que traduzem HTTP para estoque e VIEW. */
#ifndef CONTROLLER_ESTOQUE_H
#define CONTROLLER_ESTOQUE_H
#include "contexto.h"
/* Ações com assinatura uniforme Acao para a tabela de ponteiros do roteador. */

/* GET /api/produtos: lista produtos aplicando filtros opcionais ?busca= e ?baixo=0|1. */
void produtos_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* GET /api/produtos/:codigo: retorna um produto pelo código (200 ou 404). */
void produto_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/produtos: valida campos, aloca e insere na lista ordenada, registra
 * MOV_CADASTRO e salva. Libera o nó se a inserção falhar. Responde 201 ou erro. */
void produto_cadastrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* PUT /api/produtos/:codigo: edita nome, preço, mínimo e opcionais custo/+18,
 * sem alterar código nem quantidade. Responde 200 ou 400/404. */
void produto_editar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* DELETE /api/produtos/:codigo: remove do estoque se não estiver no carrinho
 * (409 EM_USO), registra MOV_REMOCAO e salva. Responde 200 ou erro. */
void produto_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/produtos/:codigo/entrada: soma unidades (e recalcula custo médio se
 * custo_centavos for informado), registra MOV_ENTRADA e salva. */
void produto_receber(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* POST /api/produtos/:codigo/saida: subtrai unidades exigindo "motivo" (e
 * "observacao" opcional), registra MOV_SAIDA e salva. */
void produto_retirar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* GET /api/movimentacoes: lista até 50 movimentações da fila circular (mais novas primeiro). */
void movimentos_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);

/* GET /api/resumo: devolve indicadores agregados de estoque, vendas e gravação. */
void resumo_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro);
#endif
