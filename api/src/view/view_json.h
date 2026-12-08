/* view_json.h — VIEW: serializa modelos sem alterar suas estruturas. */
#ifndef VIEW_JSON_H
#define VIEW_JSON_H
#include "controller/contexto.h"
#include "model/inventario.h"

/* Anexam um objeto JSON ao buffer recebido; erros ficam em Texto.erro. */
void view_produto(Texto *texto, const Produto *produto);
void view_carrinho(Texto *texto, const Carrinho *carrinho);
void view_venda(Texto *texto, const Venda *venda);
/* Escreve envelope pagamento/null, com exemplo Pix inválido de demonstração. */
void view_pagamento(Texto *texto, const Pagamento *pagamento);
void view_movimento(Texto *texto, const Movimento *movimento);
/* Resultado do inventário já aplicado: totais, motivo, observação e itens. */
void view_inventario(Texto *texto, const Inventario *inventario, MotivoMovimento motivo, const char *observacao);
void view_resumo(Texto *texto, const Contexto *contexto);
/* Traduz Resultado para status e objeto de erro; limpa corpo anterior. */
/* Acrescenta aviso ao objeto de sucesso já pronto; sem retorno. */
void view_aviso_gravacao(Texto *texto);
void view_erro(Resposta *resposta, Resultado resultado);
/* Monta erro de transporte/rota com código e mensagem explícitos. */
void view_erro_http(Resposta *resposta, int status, const char *codigo, const char *mensagem);
#endif
