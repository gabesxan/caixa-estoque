/* controller_estoque.c — CONTROLLER do estoque: lê campos, chama model e view.
 *
 * Papel no MVC: é a ponte entre o HTTP e o model do estoque. Lê e valida os
 * campos do pedido (formulário e query), chama as regras do model e escreve
 * a resposta pela view. Não guarda regra de negócio própria.
 *
 * A lista continua dona dos produtos: o controller NÃO libera nós inseridos,
 * exceto no caso de recusa em produto_cadastrar (ainda somos donos do nó). */
#include <stdlib.h>
#include <string.h>
#include "controller_estoque.h"
#include "http/formulario.h"
#include "view/view_json.h"

/* Dados dos filtros da listagem, passados como "contexto genérico" (void *).
 * "busca" é o texto para procurar (NULL ou vazio = sem busca) e "baixo"
 * indica se queremos só os produtos com estoque baixo (1) ou não (0). */
typedef struct {
    const char *busca;
    int baixo;
} Filtros;

/* Função de filtro combinada: um produto só passa se as DUAS condições forem
 * verdadeiras. Ela é um FiltroProduto (ponteiro para função) do model, então
 * pode ser passada a quem souber usar um filtro, sem saber qual é.
 * "contexto" chega como void * e aqui voltamos ao tipo Filtros (cast implícito). */
static int filtrar_combinado(const Produto *produto, const void *contexto)
{
    const Filtros *filtros = contexto; /* Recupera o tipo do contexto genérico. */
    /* Escolhemos os filtros por ponteiro: a variável recebe o endereço da função
     * e a chamada "busca(...)" executa essa função. */
    FiltroProduto busca = filtro_busca;
    FiltroProduto baixo = filtros->baixo ? filtro_estoque_baixo : filtro_todos;
    return busca(produto, filtros->busca) && baixo(produto, NULL);
}

/* Lê o campo "custo_centavos" opcional do corpo do formulário.
 *   - ausente:  OK, "informado" = 0 (não mexe no custo);
 *   - presente: confere a faixa; se válido, "informado" = 1 e "custo" recebe o valor;
 *   - inválido: RES_INVALIDO (texto não numérico ou fora da faixa).
 * Zero é um custo válido e significa "não informado" dentro do model. */
static Resultado ler_custo_opcional(const char *corpo, int *custo, int *informado)
{
    char texto[32];
    *custo = 0;
    *informado = 0;
    Resultado resultado = formulario_campo(corpo, "custo_centavos", texto, sizeof texto);
    if (resultado == RES_NAO_ENCONTRADO) return RES_OK; /* campo opcional: nada a fazer */
    if (resultado != RES_OK || formulario_inteiro(texto, custo) != RES_OK) return RES_INVALIDO;
    if (produto_validar_custo(*custo) != RES_OK) return RES_INVALIDO;
    *informado = 1;
    return RES_OK;
}

/* Lê o campo "restrito_idade" opcional (produto +18).
 *   - ausente:  OK, "informado" = 0 (cadastro usa 0; edição mantém o atual);
 *   - "0"/"1":  OK, "informado" = 1 e "restrito" recebe o valor;
 *   - outro:    RES_INVALIDO (inclusive "true", "2" ou texto vazio). */
static Resultado ler_restrito_opcional(const char *corpo, int *restrito, int *informado)
{
    char texto[8];
    *restrito = 0;
    *informado = 0;
    Resultado resultado = formulario_campo(corpo, "restrito_idade", texto, sizeof texto);
    if (resultado == RES_NAO_ENCONTRADO) return RES_OK; /* campo opcional */
    if (resultado != RES_OK || (strcmp(texto, "0") != 0 && strcmp(texto, "1") != 0)) return RES_INVALIDO;
    *restrito = texto[0] == '1';
    *informado = 1;
    return RES_OK;
}

/* Procura o produto pelo código. Se não achar, escreve o erro 404 na resposta.
 * Retorno: o endereço do produto (que continua dono da lista), ou NULL. */
static Produto *buscar(Contexto *contexto, const char *codigo, Resposta *resposta)
{
    Produto *produto = estoque_buscar(&contexto->estoque, codigo);
    if (produto == NULL) view_erro(resposta, RES_NAO_ENCONTRADO);
    return produto;
}

/* GET /api/produtos: lista os produtos, com filtros opcionais na query.
 *   ?busca=texto  → nome ou código contendo o texto (sem diferenciar maiúsculas);
 *   ?baixo=1      → só produtos com estoque baixo (0 ou ausente = todos).
 * Valor de "baixo" diferente de 0 ou 1 é erro 400. */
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
    Filtros filtros = {busca, strcmp(baixo, "1") == 0}; /* Monta o contexto dos filtros. */
    FiltroProduto aceitar = filtrar_combinado; /* A decisão de filtro é uma função. */
    int quantidade = 0;
    texto_anexar(&resposta->corpo, "{\"produtos\":[");
    /* Percorre a lista ligada do início ao fim: produto->proximo avança um nó. */
    for (const Produto *produto = contexto->estoque.inicio; produto != NULL; produto = produto->proximo) {
        if (!aceitar(produto, &filtros)) continue; /* Pula quem não passa no filtro. */
        if (quantidade++ > 0) texto_anexar(&resposta->corpo, ",");
        view_produto(&resposta->corpo, produto);
    }
    texto_formatar(&resposta->corpo, "],\"total\":%d}", quantidade);
}

/* GET /api/produtos/:codigo: devolve um produto pelo código da URL.
 * "parametro" é o código já extraído pelo roteador. */
void produto_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao;
    Produto *produto = buscar(contexto, parametro, resposta);
    if (produto != NULL) view_produto(&resposta->corpo, produto);
}

/* POST /api/produtos: cadastra um produto novo.
 * Campos: codigo, nome, preco_centavos, quantidade e estoque_minimo;
 * opcionais: custo_centavos (padrão 0) e restrito_idade=0|1 (padrão 0).
 * Fluxo: ler e validar → criar o nó com malloc → inserir na lista ordenada
 * → registrar o cadastro na fila de movimentos → salvar o CSV → responder 201.
 * Se a inserção recusar (código repetido), liberamos o nó que criamos. */
void produto_cadastrar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)parametro;
    char codigo[TAM_CODIGO], nome[TAM_NOME];
    int preco, quantidade, minimo;
    if (formulario_campo(requisicao->corpo, "codigo", codigo, sizeof codigo) != RES_OK ||
        formulario_campo(requisicao->corpo, "nome", nome, sizeof nome) != RES_OK ||
        campo_inteiro(requisicao->corpo, "preco_centavos", 0, 0, &preco) != RES_OK ||
        campo_inteiro(requisicao->corpo, "quantidade", 0, 0, &quantidade) != RES_OK ||
        campo_inteiro(requisicao->corpo, "estoque_minimo", 0, 0, &minimo) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* Custo de compra é opcional: ausente vira 0 ("não informado"). */
    int custo = 0;
    int custo_informado = 0;
    /* restrito_idade também é opcional: ausente = 0 (produto livre). */
    int restrito = 0;
    int restrito_informado = 0;
    if (ler_custo_opcional(requisicao->corpo, &custo, &custo_informado) != RES_OK ||
        ler_restrito_opcional(requisicao->corpo, &restrito, &restrito_informado) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* O model diz o motivo exato: RES_INVALIDO ou RES_EAN_INVALIDO (DV errado). */
    Resultado validacao = produto_validar(codigo, nome, preco, quantidade, minimo);
    if (validacao != RES_OK) {
        view_erro(resposta, validacao);
        return;
    }
    /* malloc dentro de produto_criar: pode devolver NULL se a memória acabou. */
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    Produto *novo = produto_criar(codigo, nome, preco, quantidade, minimo);
    if (novo == NULL) {
        view_erro(resposta, RES_SEM_MEMORIA);
        return;
    }
    novo->custo_centavos = custo; /* 0 quando o cliente não mandou custo */
    produto_definir_restrito_idade(novo, restrito); /* já validado: 0 ou 1 */
    Resultado resultado = estoque_inserir(&contexto->estoque, novo);
    if (resultado != RES_OK) {
        free(novo); /* O estoque recusou, portanto ainda somos donos do nó. */
        view_erro(resposta, resultado);
        return;
    }
    contexto_registrar(contexto, MOV_CADASTRO, novo, quantidade);
    contexto_salvar(contexto);
    resposta->status = 201; /* 201 Created: recurso novo criado. */
    view_produto(&resposta->corpo, novo);
}

/* PUT /api/produtos/:codigo: altera nome, preço e estoque mínimo.
 * O código e a quantidade NÃO mudam aqui (quantidade só muda por entrada/saída).
 * O model valida os novos valores; se estiverem errados, nada é alterado. */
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
    /* Custo e +18 só mudam se o cliente mandou o campo; sem ele, ficam como estão. */
    int custo = 0;
    int custo_informado = 0;
    int restrito = 0;
    int restrito_informado = 0;
    if (ler_custo_opcional(requisicao->corpo, &custo, &custo_informado) != RES_OK ||
        ler_restrito_opcional(requisicao->corpo, &restrito, &restrito_informado) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    Resultado resultado = produto_atualizar(produto, nome, preco, minimo);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    if (custo_informado) produto_definir_custo(produto, custo); /* já validado acima */
    /* Se o produto estiver num carrinho, o item vê a mudança pelo ponteiro:
     * marcar como +18 agora deixa o pagamento pendente de atendente. */
    if (restrito_informado) produto_definir_restrito_idade(produto, restrito);
    contexto_salvar(contexto);
    view_produto(&resposta->corpo, produto);
}

/* DELETE /api/produtos/:codigo: remove um produto do estoque.
 * Antes, confere se ele está no carrinho: se estiver, recusa (EM_USO), para
 * que o carrinho nunca aponte para memória já liberada. Depois copia os dados
 * do produto, porque o nó será liberado e a fila de movimentos precisa dos
 * campos. Por fim registra a remoção e salva o CSV. */
void produto_excluir(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao;
    Produto *produto = buscar(contexto, parametro, resposta);
    if (produto == NULL) return;
    if (carrinho_contem(&contexto->carrinho, produto)) {
        view_erro(resposta, RES_EM_USO); /* Evita ponteiro pendurado no carrinho. */
        return;
    }
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    Produto copia = *produto; /* O registro precisa dos campos após liberar o nó. */
    Resultado resultado = estoque_remover(&contexto->estoque, parametro);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    contexto_registrar(contexto, MOV_REMOCAO, &copia, copia.quantidade);
    contexto_salvar(contexto);
    texto_anexar(&resposta->corpo, "{\"mensagem\":\"Produto removido\"}");
}

/* Função comum às rotas de entrada e saída de estoque: lê a quantidade,
 * chama a operação do model (entrada soma, saída subtrai), registra na fila
 * de movimentos, salva e responde com o produto atualizado.
 * "tipo" escolhe a operação: MOV_ENTRADA ou MOV_SAIDA. Não devolve valor. */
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
    /* Só a entrada aceita custo da compra; na saída o custo não muda. */
    int custo = 0;
    int custo_informado = 0;
    if (tipo == MOV_ENTRADA &&
        ler_custo_opcional(requisicao->corpo, &custo, &custo_informado) != RES_OK) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* E2: a saída EXIGE motivo (avaria, vencimento, uso_interno, outro) e
     * aceita observação. Tudo é lido antes de mexer no estoque. */
    Movimento movimento = movimento_criar(tipo, produto, quantidade, time(NULL));
    if (tipo == MOV_SAIDA &&
        (campo_motivo(requisicao->corpo, motivo_vale_para_saida, &movimento.motivo) != RES_OK ||
         campo_observacao(requisicao->corpo, movimento.observacao) != RES_OK)) {
        view_erro(resposta, RES_INVALIDO);
        return;
    }
    /* Reserva espaço no histórico antes de mudar o estoque (C2). */
    Resultado reserva = contexto_reservar_eventos(contexto, 1);
    if (reserva != RES_OK) { view_erro(resposta, reserva); return; }
    /* Operador ?: escolhe qual função do model chamar. Com custo 0 (ausente),
     * a entrada com custo mantém o custo médio como estava. */
    Resultado resultado = tipo == MOV_ENTRADA
        ? produto_entrada_com_custo(produto, quantidade, custo)
        : produto_saida(produto, quantidade);
    if (resultado != RES_OK) { view_erro(resposta, resultado); return; }
    contexto_registrar_movimento(contexto, &movimento);
    contexto_salvar(contexto);
    view_produto(&resposta->corpo, produto);
}

/* POST /api/produtos/:codigo/entrada: soma unidades ao estoque (chegou mercadoria). */
void produto_receber(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    movimentar(contexto, requisicao, resposta, parametro, MOV_ENTRADA);
}

/* POST /api/produtos/:codigo/saida: subtrai unidades. Campos: quantidade,
 * motivo (obrigatório: avaria|vencimento|uso_interno|outro) e observacao (opcional). */
void produto_retirar(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    movimentar(contexto, requisicao, resposta, parametro, MOV_SAIDA);
}

/* GET /api/movimentacoes: lista as movimentações, da mais recente para a mais
 * antiga. A fila é circular: "fila_obter_recente(i)" calcula a posição do
 * i-ésimo item mais novo dentro do vetor, dando a volta quando preciso. */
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

/* GET /api/resumo: indicadores agregados (total de produtos, estoque baixo,
 * valor do estoque, vendas e faturamento). O cálculo é do model; a view só formata. */
void resumo_obter(Contexto *contexto, const Requisicao *requisicao, Resposta *resposta, const char *parametro)
{
    (void)requisicao; (void)parametro;
    view_resumo(&resposta->corpo, contexto);
}
