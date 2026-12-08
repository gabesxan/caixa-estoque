/* roteador.c — CAMADA HTTP → CONTROLLER (o "C" de MVC é chamado daqui).
 *
 * Papel: receber o pedido já lido pelo servidor (método + caminho) e decidir
 * qual controller deve atender. Não contém regra de negócio.
 *
 * A ideia central é uma TABELA DE PONTEIROS PARA FUNÇÃO. Em vez de um
 * "if (metodo == GET && strcmp(caminho, ...))" gigante, guardamos cada rota
 * como um dado: método, padrão do caminho e a função que a atende. Para
 * estudar: rota->acao é um ponteiro; a chamada rota->acao(...) pula para a
 * função cujo endereço está guardado nele. */
#include <string.h>
#include "roteador.h"
#include "formulario.h"
#include "controller/controller_estoque.h"
#include "controller/controller_caixa.h"
#include "controller/controller_pagamento.h"
#include "controller/controller_atendente.h"
#include "controller/controller_inventario.h"
#include "controller/controller_fila.h"
#include "view/view_json.h"

/* Uma linha da tabela de rotas. "padrao" pode conter ":codigo", que é um
 * espaço reservado para o código de barras do produto. */
typedef struct {
    const char *metodo;
    const char *padrao;
    Acao acao; /* Endereço de uma função com a assinatura do typedef. */
} Rota;

/* Confere se o caminho recebido combina com o padrão da rota.
 *
 * Retorno: 1 = combina (e "parametro" recebe o código decodificado);
 *          0 = não combina (tente a próxima rota);
 *         -1 = combina a forma, mas o código é inválido (responde 400).
 *
 * Exemplo que acompanha o código (padrão "/api/produtos/:codigo/entrada"):
 *
 *   padrao:  /api/produtos/:codigo/entrada
 *   caminho: /api/produtos/789%2001/entrada
 *
 *   1) strstr acha ":codigo" no padrão. "prefixo" = 14 caracteres
 *      ("/api/produtos/"). Comparamos esses 14 primeiros caracteres dos dois
 *      lados: se forem diferentes, a rota é outra.
 *   2) "inicio" aponta para o trecho do caminho que deve ser o código:
 *      "789%2001/entrada".
 *   3) "fim" aponta para a primeira '/' depois do código: "/entrada".
 *      Se não houver mais '/', "fim" vai para o '\0' do fim do texto.
 *   4) "sufixo" é o que vem depois de ":codigo" no padrão: "/entrada".
 *      Se "fim" não for igual a "sufixo", sobrou ou faltou trecho. Também
 *      recusamos código vazio (fim == inicio), como em "/api/produtos//entrada".
 *   5) Copiamos o trecho do código para "codificado" e terminamos com '\0'.
 *      Ponteiros não têm tamanho: por isso conferimos antes que cabe.
 *   6) Decodificamos o formato de URL: "%20" vira espaço, então
 *      "789%2001" fica "789 01". Se houver algo inválido ("%zz" ou um
 *      '\0' no meio), a função de formulário recusa e devolvemos -1.
 *   7) Recusamos '/' e '\' já decodificados. Se "%2F" virasse '/', o código
 *      seria confundido com outro segmento de caminho. Por isso, "789%2F01"
 *      devolve -1 (400 INVALIDO), e não chega a procurar o produto.
 *
 * O parâmetro "parametro" é um ponteiro para o vetor do chamador: escrevemos
 * nele e o chamador enxerga o resultado depois que a função volta. */
static int combinar(const char *padrao, const char *caminho, char parametro[TAM_CODIGO])
{
    const char *variavel = strstr(padrao, ":codigo");
    if (variavel == NULL) return strcmp(padrao, caminho) == 0;
    size_t prefixo = (size_t)(variavel - padrao);
    if (strncmp(padrao, caminho, prefixo) != 0) return 0;
    const char *inicio = caminho + prefixo;
    const char *fim = strchr(inicio, '/');
    if (fim == NULL) fim = inicio + strlen(inicio);
    const char *sufixo = variavel + strlen(":codigo");
    if (strcmp(fim, sufixo) != 0 || fim == inicio) return 0;
    char codificado[TAM_CODIGO * 3];
    size_t tamanho = (size_t)(fim - inicio); /* Aritmética de ponteiros: quantos bytes há entre os dois. */
    if (tamanho >= sizeof codificado) return -1;
    memcpy(codificado, inicio, tamanho);
    codificado[tamanho] = '\0';
    if (formulario_decodificar(codificado, parametro, TAM_CODIGO) != RES_OK ||
        strpbrk(parametro, "/\\") != NULL) return -1;
    return 1;
}

/* Recebe o estado do contexto, o pedido lido e a resposta já inicializada.
 * Percorre a tabela, chama a ação da primeira rota que combinar e, se nenhuma
 * combinar, escreve 404. Não devolve valor: o resultado vai dentro de "resposta". */
void roteador_atender(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta)
{
    /* Tabela local constante: nenhum estado global. Os nomes das funções
     * convertem-se em endereços automaticamente; não as executamos aqui. */
    const Rota rotas[] = {
        {"GET", "/api/produtos", produtos_listar},
        {"POST", "/api/produtos", produto_cadastrar},
        {"GET", "/api/produtos/:codigo", produto_obter},
        {"PUT", "/api/produtos/:codigo", produto_editar},
        {"DELETE", "/api/produtos/:codigo", produto_excluir},
        {"POST", "/api/produtos/:codigo/entrada", produto_receber},
        {"POST", "/api/produtos/:codigo/saida", produto_retirar},
        {"GET", "/api/movimentacoes", movimentos_listar},
        {"GET", "/api/resumo", resumo_obter},
        {"GET", "/api/carrinho", carrinho_obter},
        {"DELETE", "/api/carrinho", carrinho_cancelar},
        {"POST", "/api/carrinho/itens", carrinho_incluir},
        {"PUT", "/api/carrinho/itens/:codigo", carrinho_editar},
        {"DELETE", "/api/carrinho/itens/:codigo", carrinho_excluir},
        {"POST", "/api/carrinho/pagamento", carrinho_pagar},
        {"GET", "/api/vendas", vendas_listar},
        {"GET", "/api/pagamento", pagamento_obter},
        {"POST", "/api/pagamento/simular", pagamento_simular},
        {"DELETE", "/api/pagamento", pagamento_cancelar},
        {"POST", "/api/atendente/chamar", atendente_chamar},
        {"POST", "/api/atendente/liberar", atendente_liberar},
        {"POST", "/api/inventario", inventario_registrar},
        {"GET", "/api/fila", fila_obter},
        {"POST", "/api/fila", fila_entrar},
        {"POST", "/api/fila/chamar", fila_chamar}
    };
    /* O navegador faz uma requisição OPTIONS antes do pedido real (CORS).
     * Respondemos 204 sem corpo; os cabeçalhos CORS são postos pelo servidor. */
    if (strcmp(requisicao->metodo, "OPTIONS") == 0) { resposta->status = 204; return; }
    /* sizeof rotas / sizeof rotas[0] é a quantidade de linhas da tabela. */
    for (size_t i = 0; i < sizeof rotas / sizeof rotas[0]; ++i) {
        const Rota *rota = &rotas[i]; /* Ponteiro para a linha atual da tabela. */
        if (strcmp(rota->metodo, requisicao->metodo) != 0) continue;
        char parametro[TAM_CODIGO] = "";
        int combina = combinar(rota->padrao, requisicao->caminho, parametro);
        if (combina < 0) { view_erro(resposta, RES_INVALIDO); return; }
        if (combina) {
            rota->acao(contexto, requisicao, resposta, parametro); /* Chamada indireta pelo ponteiro da tabela. */
            if (resposta->status >= 200 && resposta->status < 300 && !contexto->gravacao_ok) {
                view_aviso_gravacao(&resposta->corpo);
            }
            return;
        }
    }
    view_erro_http(resposta, 404, "ROTA_INEXISTENTE", "Rota inexistente");
}
