/* controller_caixa.c — CONTROLLER: traduz campos HTTP sem duplicar regras do model. */
#include "controller_caixa.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* Escreve erro ou carrinho atual a partir do resultado recebido; sem retorno. */
static void responder_carrinho(Contexto *contexto, Resposta *resposta, Resultado resultado)
{
    if (resultado != RES_OK) view_erro(resposta, resultado);
    else view_carrinho(&resposta->corpo, &contexto->carrinho);
}

/* Consulta carrinho do contexto; requisição/parâmetro ignorados, sem retorno. */
void carrinho_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    responder_carrinho(contexto, resposta, RES_OK);
}

/* Lê código e quantidade opcional (1), busca produto e inclui referência; sem retorno. */
void carrinho_incluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char codigo[TAM_CODIGO];
    int quantidade;
    if (formulario_campo(requisicao->corpo, "codigo", codigo, sizeof codigo) != RES_OK ||
        campo_inteiro(requisicao->corpo, "quantidade", 1, 1, &quantidade) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Produto *produto = estoque_buscar(&contexto->estoque, codigo);
    Resultado resultado = produto == NULL ? RES_NAO_ENCONTRADO : carrinho_adicionar(&contexto->carrinho, produto, quantidade);
    responder_carrinho(contexto, resposta, resultado);
}

/* Lê quantidade obrigatória e troca a quantidade do código recebido; sem retorno. */
void carrinho_editar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    int quantidade;
    Resultado resultado = campo_inteiro(requisicao->corpo, "quantidade", 0, 0, &quantidade);
    if (resultado == RES_OK) resultado = carrinho_alterar(&contexto->carrinho, parametro, quantidade);
    responder_carrinho(contexto, resposta, resultado);
}

/* Remove somente item do código recebido, preservando produto; sem retorno. */
void carrinho_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao;
    responder_carrinho(contexto, resposta, carrinho_remover(&contexto->carrinho, parametro));
}

/* Esvazia carrinho, sem baixar estoque; requisição/parâmetro ignorados. */
void carrinho_cancelar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    carrinho_esvaziar(&contexto->carrinho);
    responder_carrinho(contexto, resposta, RES_OK);
}

/* Traduz forma/recebido, chama regra atômica de compra e salva estoque; sem retorno. */
void carrinho_pagar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char texto[32];
    FormaPagamento forma;
    int recebido;
    if (formulario_campo(requisicao->corpo, "forma", texto, sizeof texto) != RES_OK ||
        forma_pagamento_de_texto(texto, &forma) != RES_OK ||
        campo_inteiro(requisicao->corpo, "recebido_centavos", forma != PAGAMENTO_DINHEIRO, 0, &recebido) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    const Venda *venda = NULL;
    Resultado resultado = caixa_finalizar(&contexto->carrinho, &contexto->vendas,
                                          &contexto->movimentos, forma, recebido, &venda);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    contexto_salvar(contexto);
    resposta->status = 201;
    view_venda(&resposta->corpo, venda);
}

/* Escreve até 20 vendas do topo da pilha; total informa tamanho completo do histórico. */
void vendas_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    texto_anexar(&resposta->corpo, "{\"vendas\":[");
    int quantidade = 0;
    for (const Venda *venda = contexto->vendas.topo; venda != NULL && quantidade < 20; venda = venda->abaixo) {
        if (quantidade++ > 0) texto_anexar(&resposta->corpo, ",");
        view_venda(&resposta->corpo, venda);
    }
    texto_formatar(&resposta->corpo, "],\"total\":%d}", contexto->vendas.tamanho);
}
