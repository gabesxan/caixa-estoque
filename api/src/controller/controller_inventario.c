/* controller_inventario.c — CONTROLLER de POST /api/inventario (E1).
 *
 * Papel no MVC: lê o formulário, pede ao MODEL (inventario.c) para validar a
 * lista INTEIRA, e só então aplica, registra os movimentos e salva. A regra
 * "validar tudo, depois aplicar" fica no model; aqui só seguimos a ordem:
 *
 *   1. ler campos (motivo, observação, contagens)   → erro: 400, nada muda
 *   2. inventario_preparar (formato, códigos, limite) → erro: 400/404, nada muda
 *   3. reservar espaço no histórico                  → erro: 500, nada muda
 *   4. inventario_aplicar + registrar + salvar        → não falha
 */
#include <string.h>
#include "controller_inventario.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* 100 itens de "codigo:contagem," cabem com folga: 100 x (31 + 1 + 6 + 1). */
#define TAM_CONTAGENS 4096

/* POST /api/inventario. Campos: contagens ("codigo:contagem,..."), motivo
 * (erro_contagem|perda_nao_registrada|avaria|outro) e observacao (opcional).
 * Responde 200 com {"inventario": {...}}; 409 se houver pagamento pendente. */
void inventario_registrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    /* O carrinho usa as quantidades do estoque: com cartão/pix esperando
     * aprovação, não mexemos nelas (mesma trava da C4). */
    Resultado trava = pagamento_permitir_edicao(&contexto->pagamento);
    if (trava != RES_OK) { view_erro(resposta, trava); return; }

    MotivoMovimento motivo;
    char observacao[TAM_OBSERVACAO];
    char contagens[TAM_CONTAGENS];
    if (campo_motivo(requisicao->corpo, motivo_vale_para_inventario, &motivo) != RES_OK ||
        campo_observacao(requisicao->corpo, observacao) != RES_OK ||
        formulario_campo(requisicao->corpo, "contagens", contagens, sizeof contagens) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }

    /* Passo 1 (model): valida tudo e monta o vetor; em erro nada mudou. */
    Inventario inventario;
    Resultado resultado = inventario_preparar(&inventario, &contexto->estoque, contagens);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }

    /* Reserva um evento por item ajustado ANTES de aplicar (padrão da C2). */
    Resultado reserva = contexto_reservar_eventos(contexto, (size_t)inventario_ajustes(&inventario));
    if (reserva != RES_OK) {
        inventario_liberar(&inventario);
        view_erro(resposta, reserva);
        return;
    }

    /* Passo 2 (model): aplica. Depois, um movimento por item com diferença. */
    inventario_aplicar(&inventario);
    for (int i = 0; i < inventario.quantidade; ++i) {
        const ItemInventario *item = &inventario.itens[i];
        int diferenca = inventario_diferenca(item);
        if (diferenca == 0) continue; /* só conferido: não gera movimento */
        Movimento movimento = movimento_criar(MOV_INVENTARIO, item->produto, diferenca, time(NULL));
        movimento.motivo = motivo;
        strcpy(movimento.observacao, observacao); /* mesmo tamanho: TAM_OBSERVACAO */
        movimento.saldo_anterior = item->saldo_anterior;
        movimento.saldo_novo = item->contagem;
        contexto_registrar_movimento(contexto, &movimento);
    }
    contexto_salvar(contexto); /* estoque e log, como nas outras alterações */
    view_inventario(&resposta->corpo, &inventario, motivo, observacao);
    inventario_liberar(&inventario); /* a resposta já copiou tudo que precisava */
}
