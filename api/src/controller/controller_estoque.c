/* controller_estoque.c — CONTROLLER do MVC: lê campos, chama model e view.
 * A lista continua dona dos produtos; o controller não libera nós inseridos. */
#include <stdlib.h>
#include <string.h>
#include "controller_estoque.h"
#include "http/formulario.h"
#include "view/view_json.h"

typedef struct {
    const char *busca;
    int baixo;
} Filtros;

/* Combina os filtros de model recebidos pelo contexto; retorna 1 se ambos aceitam. */
static int filtrar_combinado(const Produto *produto, const void *contexto)
{
    const Filtros *filtros = contexto; /* Recupera o tipo do contexto genérico. */
    FiltroProduto busca = filtro_busca;
    FiltroProduto baixo = filtros->baixo ? filtro_estoque_baixo : filtro_todos;
    return busca(produto, filtros->busca) && baixo(produto, NULL);
}

/* Busca código recebido; devolve nó emprestado ou NULL após escrever erro. */
static Produto *buscar(Contexto *contexto, const char *codigo, Resposta *resposta)
{
    Produto *produto = estoque_buscar(&contexto->estoque, codigo);
    if (produto == NULL) view_erro(resposta, RES_NAO_ENCONTRADO);
    return produto;
}

/* Lê query opcional e serializa produtos aceitos por ponteiro para filtro; sem retorno. */
void produtos_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char busca[LIMITE_CABECALHOS + 1] = "";
    char baixo[8] = "";
    Resultado rbusca = formulario_campo(requisicao->query, "busca", busca, sizeof busca);
    Resultado rbaixo = formulario_campo(requisicao->query, "baixo", baixo, sizeof baixo);
    if (rbusca == RES_INVALIDO || rbaixo == RES_INVALIDO ||
        (rbaixo == RES_OK && strcmp(baixo, "0") != 0 && strcmp(baixo, "1") != 0)) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Filtros filtros = {busca, strcmp(baixo, "1") == 0};
    FiltroProduto aceitar = filtrar_combinado; /* A decisão de filtro é uma função. */
    int quantidade = 0;
    texto_anexar(&resposta->corpo, "{\"produtos\":[");
    for (const Produto *produto = contexto->estoque.inicio; produto != NULL; produto = produto->proximo) {
        if (!aceitar(produto, &filtros)) continue;
        if (quantidade++ > 0) texto_anexar(&resposta->corpo, ",");
        view_produto(&resposta->corpo, produto);
    }
    texto_formatar(&resposta->corpo, "],\"total\":%d}", quantidade);
}

/* Consulta produto pelo parâmetro da rota e escreve JSON ou erro; sem retorno. */
void produto_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao;
    Produto *produto = buscar(contexto, parametro, resposta);
    if (produto != NULL) view_produto(&resposta->corpo, produto);
}

/* Valida corpo, cria e insere nó, salva cópia e registra cadastro; sem retorno. */
void produto_cadastrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char codigo[TAM_CODIGO], nome[TAM_NOME];
    int preco, quantidade, minimo;
    if (formulario_campo(requisicao->corpo, "codigo", codigo, sizeof codigo) != RES_OK ||
        formulario_campo(requisicao->corpo, "nome", nome, sizeof nome) != RES_OK ||
        campo_inteiro(requisicao->corpo, "preco_centavos", 0, 0, &preco) != RES_OK ||
        campo_inteiro(requisicao->corpo, "quantidade", 0, 0, &quantidade) != RES_OK ||
        campo_inteiro(requisicao->corpo, "estoque_minimo", 0, 0, &minimo) != RES_OK ||
        produto_validar(codigo, nome, preco, quantidade, minimo) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Produto *novo = produto_criar(codigo, nome, preco, quantidade, minimo);
    if (novo == NULL) {
        view_erro(resposta, RES_SEM_MEMORIA);
        return;
    }
    Resultado resultado = estoque_inserir(&contexto->estoque, novo);
    if (resultado != RES_OK) {
        free(novo); /* O estoque recusou, portanto ainda somos donos do nó. */
        view_erro(resposta, resultado);
        return;
    }
    fila_registrar(&contexto->movimentos, MOV_CADASTRO, novo, quantidade);
    contexto_salvar(contexto);
    resposta->status = 201;
    view_produto(&resposta->corpo, novo);
}

/* Lê campos editáveis da requisição e delega validação ao model; sem retorno. */
void produto_editar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    Produto *produto = buscar(contexto, parametro, resposta);
    if (produto == NULL) return;
    char nome[TAM_NOME];
    int preco, minimo;
    if (formulario_campo(requisicao->corpo, "nome", nome, sizeof nome) != RES_OK ||
        campo_inteiro(requisicao->corpo, "preco_centavos", 0, 0, &preco) != RES_OK ||
        campo_inteiro(requisicao->corpo, "estoque_minimo", 0, 0, &minimo) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Resultado resultado = produto_atualizar(produto, nome, preco, minimo);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    contexto_salvar(contexto);
    view_produto(&resposta->corpo, produto);
}

/* Protege referência do carrinho antes de remover código; registra cópia e salva. */
void produto_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao;
    Produto *produto = buscar(contexto, parametro, resposta);
    if (produto == NULL) return;
    if (carrinho_contem(&contexto->carrinho, produto)) {
        view_erro(resposta, RES_EM_USO); /* Evita ponteiro pendurado no carrinho. */
        return;
    }
    Produto copia = *produto; /* O registro precisa dos campos após liberar o nó. */
    Resultado resultado = estoque_remover(&contexto->estoque, parametro);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    fila_registrar(&contexto->movimentos, MOV_REMOCAO, &copia, copia.quantidade);
    contexto_salvar(contexto);
    texto_anexar(&resposta->corpo, "{\"mensagem\":\"Produto removido\"}");
}

/* Traduz quantidade e tipo em entrada/saída de model; salva e serializa resultado. */
static void movimentar(Contexto *contexto, const Requisicao *requisicao,
                       Resposta *resposta, const char *codigo, TipoMovimento tipo)
{
    Produto *produto = buscar(contexto, codigo, resposta);
    if (produto == NULL) return;
    int quantidade;
    if (campo_inteiro(requisicao->corpo, "quantidade", 0, 0, &quantidade) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Resultado resultado = tipo == MOV_ENTRADA ? produto_entrada(produto, quantidade) : produto_saida(produto, quantidade);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    fila_registrar(&contexto->movimentos, tipo, produto, quantidade);
    contexto_salvar(contexto);
    view_produto(&resposta->corpo, produto);
}

/* Delega entrada do código/quantidade recebidos; sem retorno. */
void produto_receber(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    movimentar(contexto, requisicao, resposta, parametro, MOV_ENTRADA);
}

/* Delega saída do código/quantidade recebidos; sem retorno. */
void produto_retirar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    movimentar(contexto, requisicao, resposta, parametro, MOV_SAIDA);
}

/* Consulta fila do contexto em ordem recente e escreve coleção; sem retorno. */
void movimentos_listar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    texto_anexar(&resposta->corpo, "{\"movimentacoes\":[");
    for (int i = 0; i < contexto->movimentos.quantidade; ++i) {
        if (i > 0) texto_anexar(&resposta->corpo, ",");
        view_movimento(&resposta->corpo, fila_obter_recente(&contexto->movimentos, i));
    }
    texto_anexar(&resposta->corpo, "]}");
}

/* Delega resumo do contexto à view; requisição/parâmetro não são usados. */
void resumo_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    view_resumo(&resposta->corpo, contexto);
}
