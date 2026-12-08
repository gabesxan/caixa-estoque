/* controller_atendente.c — CONTROLLER do chamado de atendente e da liberação +18.
 *
 * Papel no MVC: lê o formulário, chama o MODEL do carrinho (que guarda o
 * chamado e a flag "liberado" de cada item) e pede à VIEW o carrinho em JSON.
 *
 * É uma SIMULAÇÃO: não há login de atendente. Quem chama "liberar" é tratado
 * como o atendente que conferiu o documento do cliente.
 *
 * Por que estas rotas NÃO checam pagamento_permitir_edicao? Chamar e liberar
 * não mudam itens nem total do carrinho; por isso continuam permitidas com
 * um pagamento de cartão/pix pendente (o cliente pode pedir ajuda na espera). */
#include "controller_atendente.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* POST /api/atendente/chamar: abre o chamado com motivo "ajuda" ou "idade".
 * Parâmetros: contexto (estado), requisição com o campo "motivo", resposta.
 * Registra o evento no histórico e responde 200 com o carrinho. */
void atendente_chamar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char texto[16];
    ChamadoAtendente motivo = CHAMADO_NENHUM;
    if (formulario_campo(requisicao->corpo, "motivo", texto, sizeof texto) != RES_OK ||
        chamado_de_texto(texto, &motivo) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* Reserva antes de mudar o estado: sem memória, nada muda. */
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    carrinho_chamar_atendente(&contexto->carrinho, motivo); /* motivo já validado */
    /* O motivo do chamado vai para o histórico no campo "motivo" (ajuda/idade). */
    Movimento evento = movimento_criar(MOV_ATENDENTE_CHAMADO, NULL, 0, time(NULL));
    evento.motivo = motivo == CHAMADO_IDADE ? MOTIVO_IDADE : MOTIVO_AJUDA;
    contexto_registrar_movimento(contexto, &evento);
    contexto_salvar(contexto); /* Só o log de eventos muda; o estoque é regravado igual. */
    view_carrinho(&resposta->corpo, &contexto->carrinho);
}

/* POST /api/atendente/liberar: o atendente libera todos os itens +18 atuais
 * e encerra o chamado. Funciona sem chamado aberto (atendente passou por perto).
 * O evento guarda quantas unidades +18 foram liberadas. Responde 200 com o carrinho. */
void atendente_liberar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    int unidades = carrinho_liberar_atendente(&contexto->carrinho);
    contexto_registrar(contexto, MOV_ATENDENTE_LIBERADO, NULL, unidades);
    contexto_salvar(contexto);
    view_carrinho(&resposta->corpo, &contexto->carrinho);
}
