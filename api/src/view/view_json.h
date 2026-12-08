/* view_json.h — VIEW: serializa modelos sem alterar suas estruturas. */
#ifndef VIEW_JSON_H
#define VIEW_JSON_H
#include "controller/contexto.h"
#include "model/inventario.h"

/* Anexa um produto como objeto JSON em "texto" (inclui estoque_baixo e margem_bp).
 * Somente leitura em "produto"; erros de memória ficam em texto->erro. */
void view_produto(Texto *texto, const Produto *produto);

/* Anexa o carrinho como objeto JSON em "texto" (itens, totais, +18 e atendimento).
 * Somente leitura em "carrinho"; erros de memória ficam em texto->erro. */
void view_carrinho(Texto *texto, const Carrinho *carrinho);

/* Anexa uma venda fechada em JSON (itens copiados e troco decomposto).
 * Somente leitura em "venda"; erros de memória ficam em texto->erro. */
void view_venda(Texto *texto, const Venda *venda);

/* Anexa envelope {"pagamento": ...} ou {"pagamento": null}, com texto Pix
 * fictício de demonstração quando forma == PAGAMENTO_PIX. */
void view_pagamento(Texto *texto, const Pagamento *pagamento);

/* Anexa uma movimentação em JSON (campos não aplicáveis saem como null).
 * Somente leitura em "movimento"; erros de memória ficam em texto->erro. */
void view_movimento(Texto *texto, const Movimento *movimento);

/* Anexa resultado do inventário já aplicado (totais, motivo, observação e itens).
 * Somente leitura em "inventario"; erros de memória ficam em texto->erro. */
void view_inventario(Texto *texto, const Inventario *inventario, MotivoMovimento motivo, const char *observacao);

/* Anexa indicadores agregados do sistema (estoque, vendas, faturamento e gravacao_ok).
 * Somente leitura em "contexto"; erros de memória ficam em texto->erro. */
void view_resumo(Texto *texto, const Contexto *contexto);

/* Acrescenta o campo "aviso" a um objeto JSON de sucesso já fechado ('}');
 * não altera o status HTTP nem faz nada se texto->erro estiver marcado. */
void view_aviso_gravacao(Texto *texto);

/* Traduz Resultado para status HTTP e objeto JSON de erro; limpa corpo anterior. */
void view_erro(Resposta *resposta, Resultado resultado);

/* Monta resposta de erro HTTP com status, código e mensagem explícitos;
 * libera qualquer corpo parcial anterior antes de escrever. */
void view_erro_http(Resposta *resposta, int status, const char *codigo, const char *mensagem);
#endif
