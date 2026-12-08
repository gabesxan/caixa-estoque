/* controller_pagamento.c — CONTROLLER: traduz simulação HTTP para a máquina.
 * Não aprova dinheiro real. Reserva memória para auditoria antes de transitar,
 * e só a aprovação do model pode finalizar/baixar o estoque. */
#include <string.h>
#include "controller_pagamento.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* GET: consulta estado do contexto; requisição/parâmetro ignorados, sem retorno. */
void pagamento_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    view_pagamento(&resposta->corpo, &contexto->pagamento);
}

/* POST: lê aprovado/recusado e solicita transição; retorna venda ou estado pela resposta.
 * Falha de estoque/memória na finalização é devolvida e deixa a máquina RECUSADO. */
void pagamento_simular(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    if (contexto->pagamento.estado != PAGAMENTO_PENDENTE) {
        view_erro(resposta, RES_SEM_PAGAMENTO_PENDENTE);
        return;
    }
    char resultado[16];
    if (formulario_campo(requisicao->corpo, "resultado", resultado, sizeof resultado) != RES_OK ||
        (strcmp(resultado, "aprovado") != 0 && strcmp(resultado, "recusado") != 0)) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    int aprovado = strcmp(resultado, "aprovado") == 0;
    size_t eventos = 1; /* Uma recusa, inclusive se caixa_finalizar falhar. */
    if (aprovado) {
        for (const ItemCarrinho *item = contexto->carrinho.inicio; item != NULL; item = item->proximo) ++eventos;
    }
    Resultado reserva = contexto_reservar_eventos(contexto, eventos);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    if (!aprovado) {
        Resultado transicao = pagamento_recusar(&contexto->pagamento);
        if (transicao != RES_OK) { view_erro(resposta, transicao); return; }
        contexto_registrar(contexto, MOV_PAGAMENTO_RECUSADO, NULL, 0);
        contexto_salvar(contexto);
        view_pagamento(&resposta->corpo, &contexto->pagamento);
        return;
    }
    const Venda *venda = NULL; /* Endereço emprestado da pilha após aprovação. */
    Resultado transicao = pagamento_aprovar(&contexto->pagamento, &contexto->carrinho,
                                            &contexto->vendas, &contexto->movimentos, &venda);
    if (transicao != RES_OK) {
        contexto_registrar(contexto, MOV_PAGAMENTO_RECUSADO, NULL, 0);
        contexto_salvar(contexto);
        view_erro(resposta, transicao);
        return;
    }
    contexto_registrar_venda(contexto, venda);
    contexto_encerrar_atendimento(contexto); /* venda aprovada: chama o próximo da fila */
    contexto_salvar(contexto);
    resposta->status = 201;
    view_venda(&resposta->corpo, venda);
}

/* DELETE: encerra pagamento (inclusive recusado), conservando itens; sem retorno. */
void pagamento_cancelar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    if (contexto->pagamento.estado != PAGAMENTO_NENHUM) {
        Resultado reserva = contexto_reservar_eventos(contexto, 1);
        if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
        pagamento_desistir(&contexto->pagamento);
        contexto_registrar(contexto, MOV_PAGAMENTO_DESISTIDO, NULL, 0);
        contexto_salvar(contexto);
    }
    view_pagamento(&resposta->corpo, &contexto->pagamento);
}
