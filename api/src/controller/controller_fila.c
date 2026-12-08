/* controller_fila.c — CONTROLLER da fila de clientes.
 *
 * PONTEIROS e POSSE:
 *   - enquanto espera, cada Cliente (malloc) pertence à fila do contexto;
 *   - fila_clientes_chamar DESLIGA o nó do início e devolve o endereço:
 *     a partir daí "contexto->atendido" é o dono;
 *   - contexto_encerrar_atendimento dá o free quando a venda é aprovada
 *     ou a compra é cancelada.
 * O carrinho do caixa continua sendo contexto->carrinho; o cliente atendido
 * só identifica quem está no caixa. */
#include "controller_fila.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* Escreve {"nome":"...","senha":n} de um cliente (só leitura: const). */
static void anexar_cliente(Texto *texto, const Cliente *cliente)
{
    texto_anexar(texto, "{\"nome\":");
    texto_anexar_json_string(texto, cliente->nome);
    texto_formatar(texto, ",\"senha\":%d}", cliente->senha);
}

/* VIEW da fila: percorre a lista do início ao fim seguindo "proximo". */
static void responder_fila(const Contexto *contexto, Resposta *resposta)
{
    Texto *t = &resposta->corpo;
    texto_anexar(t, "{\"atendendo\":");
    if (contexto->atendido == NULL) texto_anexar(t, "null");
    else anexar_cliente(t, contexto->atendido);
    texto_anexar(t, ",\"fila\":[");
    for (const Cliente *c = contexto->fila.inicio; c != NULL; c = c->proximo) {
        if (c != contexto->fila.inicio) texto_anexar(t, ",");
        anexar_cliente(t, c);
    }
    texto_formatar(t, "],\"tamanho\":%d}", fila_clientes_tamanho(&contexto->fila));
}

void fila_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    responder_fila(contexto, resposta);
}

void fila_entrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char nome[TAM_NOME_CLIENTE + 8];
    if (formulario_campo(requisicao->corpo, "nome", nome, sizeof nome) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Resultado r = fila_clientes_entrar(&contexto->fila, nome, NULL); /* enqueue O(1) */
    if (r != RES_OK) { view_erro(resposta, r); return; }
    resposta->status = 201;
    responder_fila(contexto, resposta);
}

void fila_chamar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    if (contexto->atendido != NULL &&
        (!carrinho_vazio(&contexto->carrinho) || pagamento_permitir_edicao(&contexto->pagamento) != RES_OK)) {
        view_erro_http(resposta, 409, "CAIXA_OCUPADO", "Termine ou cancele a compra atual antes de chamar o próximo");
        return;
    }
    if (fila_clientes_vazia(&contexto->fila)) {
        view_erro_http(resposta, 409, "FILA_VAZIA", "Ninguém na fila");
        return;
    }
    contexto_encerrar_atendimento(contexto);                 /* dispensa quem não comprou nada */
    contexto->atendido = fila_clientes_chamar(&contexto->fila); /* dequeue O(1): posse passa ao contexto */
    responder_fila(contexto, resposta);
}
