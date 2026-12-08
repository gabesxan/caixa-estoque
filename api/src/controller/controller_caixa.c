/* controller_caixa.c — CONTROLLER do caixa de autoatendimento.
 *
 * Papel no MVC: recebe o pedido já roteado, lê os campos do formulário,
 * chama o MODEL (carrinho, caixa, pilha de vendas) e pede à VIEW o JSON.
 * Traduz texto em tipos e resultado em resposta HTTP. A regra de negócio
 * (estoque, troco, total) fica no model, não aqui.
 *
 * Cada função segue o mesmo roteiro: 1) ler e validar os campos;
 * 2) chamar o model; 3) responder com a view. */
#include "controller_caixa.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* Escreve a resposta do carrinho: se o resultado for erro, escreve o erro
 * com o status certo; senão escreve o carrinho atual. Não devolve valor. */
static void responder_carrinho(Contexto *contexto, Resposta *resposta, Resultado resultado)
{
    if (resultado != RES_OK) view_erro(resposta, resultado);
    else view_carrinho(&resposta->corpo, &contexto->carrinho);
}

/* GET /api/carrinho: devolve o carrinho atual. Os parâmetros não são usados:
 * o "(void)" avisa o compilador que eles foram ignorados de propósito. */
void carrinho_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    responder_carrinho(contexto, resposta, RES_OK);
}

/* POST /api/carrinho/itens: adiciona um produto ao carrinho.
 * Campos: "codigo" (obrigatório) e "quantidade" (opcional, padrão 1).
 * Procuramos o produto no estoque e o carrinho guarda só um PONTEIRO para ele
 * (sem copiar). Por isso o carrinho não libera produtos. */
void carrinho_incluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }
    (void)parametro;
    char codigo[TAM_CODIGO];
    int quantidade;
    if (formulario_campo(requisicao->corpo, "codigo", codigo, sizeof codigo) != RES_OK ||
        campo_inteiro(requisicao->corpo, "quantidade", 1, 1, &quantidade) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* Confere o EAN antes de buscar: código com DV errado é "inválido", não "não encontrado". */
    if (codigo_conferir_ean(codigo) != RES_OK) {
        view_erro(resposta, RES_EAN_INVALIDO);
        return;
    }
    /* estoque_buscar devolve o endereço do produto dentro da lista, ou NULL. */
    Produto *produto = estoque_buscar(&contexto->estoque, codigo);
    Resultado resultado = produto == NULL ? RES_NAO_ENCONTRADO : carrinho_adicionar(&contexto->carrinho, produto, quantidade);
    responder_carrinho(contexto, resposta, resultado);
}

/* PUT /api/carrinho/itens/:codigo: troca a quantidade de um item do carrinho.
 * "parametro" é o código que veio na URL. Quantidade 0 remove o item (regra do model). */
void carrinho_editar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }
    int quantidade;
    Resultado resultado = campo_inteiro(requisicao->corpo, "quantidade", 0, 0, &quantidade);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    if (quantidade == 0) { carrinho_excluir(contexto, requisicao, resposta, parametro); return; }
    responder_carrinho(contexto, resposta, carrinho_alterar(&contexto->carrinho, parametro, quantidade));
}

/* DELETE /api/carrinho/itens/:codigo: tira um item do carrinho.
 * Só mexe no carrinho: o produto continua no estoque, intacto. */
void carrinho_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }
    (void)requisicao;
    ItemCarrinho *item = carrinho_buscar(&contexto->carrinho, parametro);
    if (item == NULL) { view_erro(resposta, RES_NAO_ENCONTRADO); return; }
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    Produto produto = *item->produto; /* Salva campos antes de liberar o item. */
    int quantidade = item->quantidade;
    Resultado resultado = carrinho_remover(&contexto->carrinho, parametro);
    contexto_registrar(contexto, MOV_ITEM_REMOVIDO, &produto, quantidade);
    contexto_salvar(contexto);
    responder_carrinho(contexto, resposta, resultado);
}

/* DELETE /api/carrinho: cancela a compra inteira. Esvazia o carrinho sem
 * baixar o estoque, porque a baixa só acontece no pagamento. Esvaziar também
 * encerra o chamado de atendente (o cliente foi embora). */
void carrinho_cancelar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }
    (void)requisicao; (void)parametro;
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    int quantidade = carrinho_total_unidades(&contexto->carrinho);
    carrinho_esvaziar(&contexto->carrinho);
    contexto_registrar(contexto, MOV_CANCELAMENTO, NULL, quantidade);
    contexto_encerrar_atendimento(contexto); /* compra cancelada: chama o próximo da fila */
    contexto_salvar(contexto);
    responder_carrinho(contexto, resposta, RES_OK);
}

/* POST /api/carrinho/pagamento: finaliza a compra.
 * Campos: "forma" (dinheiro, cartao ou pix) e "recebido_centavos".
 * "recebido_centavos" é obrigatório só em dinheiro, porque é ele que gera o
 * troco. Em cartão e pix o campo é opcional e vale 0.
 * Se o pagamento der certo: 201 com a venda, e salvamos o estoque no CSV. */
void carrinho_pagar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }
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
    /* Cartão/Pix só iniciam espera. A baixa acontecerá na rota de simulação. */
    if (forma != PAGAMENTO_DINHEIRO) {
        Resultado resultado = pagamento_solicitar(&contexto->pagamento, &contexto->carrinho, forma);
        if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
        resposta->status = 202;
        view_pagamento(&resposta->corpo, &contexto->pagamento);
        return;
    }
    /* "venda" é um ponteiro de saída: o model preenche com a venda criada. */
    size_t itens = 0;
    for (const ItemCarrinho *item = contexto->carrinho.inicio; item != NULL; item = item->proximo) ++itens;
    Resultado reserva = contexto_reservar_eventos(contexto, itens);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    const Venda *venda = NULL;
    Resultado resultado = caixa_finalizar(&contexto->carrinho, &contexto->vendas,
                                          &contexto->movimentos, forma, recebido, &venda);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    pagamento_desistir(&contexto->pagamento); /* Dinheiro encerra eventual recusa anterior. */
    contexto_registrar_venda(contexto, venda);
    contexto_encerrar_atendimento(contexto); /* venda feita: chama o próximo da fila */
    contexto_salvar(contexto); /* A baixa de estoque precisa ir para o disco. */
    resposta->status = 201;    /* 201 Created: uma venda nova foi registrada. */
    view_venda(&resposta->corpo, venda);
}

/* GET /api/vendas: lista as vendas mais recentes, no máximo 20.
 * A pilha guarda a venda mais nova no topo. Descemos por "abaixo" (o próximo
 * elemento, mais antigo), parando em 20. "total" informa quantas vendas
 * existem no histórico completo, mesmo que só 20 sejam mostradas. */
void vendas_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    texto_anexar(&resposta->corpo, "{\"vendas\":[");
    int quantidade = 0;
    for (const Venda *venda = contexto->vendas.topo; venda != NULL && quantidade < 20; venda = venda->abaixo) {
        if (quantidade++ > 0) texto_anexar(&resposta->corpo, ","); /* Vírgula entre itens, não antes do primeiro. */
        view_venda(&resposta->corpo, venda);
    }
    texto_formatar(&resposta->corpo, "],\"total\":%d}", contexto->vendas.tamanho);
}
