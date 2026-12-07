/* roteador.c — liga HTTP a controllers por TABELA DE PONTEIROS PARA FUNÇÃO.
 * Em vez de um grande if por rota, percorremos dados: método, padrão e ação.
 * Chamar rota->acao(...) executa a função cujo endereço foi guardado na tabela. */
#include <string.h>
#include "roteador.h"
#include "formulario.h"
#include "controller/controller_estoque.h"
#include "controller/controller_caixa.h"
#include "view/view_json.h"

typedef struct {
    const char *metodo;
    const char *padrao;
    Acao acao; /* Endereço de uma função com a assinatura do typedef. */
} Rota;

/* Compara padrão/caminho, copiando :codigo decodificado; 1 combina, 0 não, -1 inválido. */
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
    size_t tamanho = (size_t)(fim - inicio);
    if (tamanho >= sizeof codificado) return -1;
    memcpy(codificado, inicio, tamanho);
    codificado[tamanho] = '\0';
    if (formulario_decodificar(codificado, parametro, TAM_CODIGO) != RES_OK ||
        strpbrk(parametro, "/\\") != NULL) return -1;
    return 1;
}

/* Recebe estado, pedido e resposta inicializada; despacha uma ação ou escreve erro. */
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
        {"GET", "/api/vendas", vendas_listar}
    };
    if (strcmp(requisicao->metodo, "OPTIONS") == 0) { resposta->status = 204; return; }
    for (size_t i = 0; i < sizeof rotas / sizeof rotas[0]; ++i) {
        const Rota *rota = &rotas[i]; /* Ponteiro para a linha atual da tabela. */
        if (strcmp(rota->metodo, requisicao->metodo) != 0) continue;
        char parametro[TAM_CODIGO] = "";
        int combina = combinar(rota->padrao, requisicao->caminho, parametro);
        if (combina < 0) { view_erro(resposta, RES_INVALIDO); return; }
        if (combina) {
            rota->acao(contexto, requisicao, resposta, parametro); /* Chamada indireta! */
            return;
        }
    }
    view_erro_http(resposta, 404, "ROTA_INEXISTENTE", "Rota inexistente");
}
