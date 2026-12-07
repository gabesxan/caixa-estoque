/* test_modelos.c — testes dos contratos públicos, sem biblioteca externa.
 * Cada cenário cria seus dados e libera os nós que possui ao terminar. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/caixa.h"

static int verificacoes;

/* CONFERE avalia a expressão uma vez; em falha mostra arquivo e linha.
 * do/while permite usar a macro como uma instrução normal, com ';'. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Cria um produto de teste pelo código; devolve um nó pertencente ao chamador. */
static Produto *criar(const char *codigo)
{
    Produto *produto = produto_criar(codigo, "Cafe", 250, 10, 2);
    CONFERE(produto != NULL);
    return produto;
}

/* Verifica validação e alterações; não recebe parâmetros nem devolve valor. */
static void testar_produto(void)
{
    char codigo_longo[TAM_CODIGO + 1];
    char nome_longo[TAM_NOME + 1];
    memset(codigo_longo, 'A', sizeof codigo_longo - 1);
    codigo_longo[sizeof codigo_longo - 1] = '\0';
    memset(nome_longo, 'B', sizeof nome_longo - 1);
    nome_longo[sizeof nome_longo - 1] = '\0';
    CONFERE(produto_validar("A1", "Cafe", 1, 0, 0) == RES_OK);
    CONFERE(produto_validar(NULL, "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A-1", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("Á1", "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar(codigo_longo, "Cafe", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", nome_longo, 1, 0, 0) == RES_INVALIDO);
    codigo_longo[TAM_CODIGO - 1] = '\0';
    nome_longo[TAM_NOME - 1] = '\0';
    CONFERE(produto_validar(codigo_longo, nome_longo, 1, 0, 0) == RES_OK);
    CONFERE(produto_validar("A1", NULL, 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe;leite", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe\nleite", 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 0, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", PRECO_MAXIMO + 1, 0, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, -1, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, QUANTIDADE_MAXIMA + 1, 0) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, 0, -1) == RES_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 1, 0, QUANTIDADE_MAXIMA + 1) == RES_INVALIDO);
    CONFERE(produto_validar("Az09", "Café", PRECO_MAXIMO,
                            QUANTIDADE_MAXIMA, QUANTIDADE_MAXIMA) == RES_OK);
    Produto *produto = criar("A1");
    CONFERE(produto_atualizar(produto, "Novo cafe", 300, 4) == RES_OK);
    CONFERE(strcmp(produto->codigo, "A1") == 0 && produto->quantidade == 10);
    CONFERE(produto_atualizar(produto, "invalido;", 1, 0) == RES_INVALIDO);
    CONFERE(strcmp(produto->nome, "Novo cafe") == 0 && produto->preco_centavos == 300);
    CONFERE(produto_entrada(produto, 5) == RES_OK && produto->quantidade == 15);
    CONFERE(produto_entrada(produto, 0) == RES_INVALIDO);
    CONFERE(produto_entrada(produto, INT_MAX) == RES_INVALIDO);
    CONFERE(produto_entrada(produto, QUANTIDADE_MAXIMA - 15) == RES_OK);
    CONFERE(produto_entrada(produto, 1) == RES_INVALIDO && produto->quantidade == QUANTIDADE_MAXIMA);
    CONFERE(produto_saida(produto, QUANTIDADE_MAXIMA - 15) == RES_OK);
    CONFERE(produto_saida(produto, 16) == RES_SEM_ESTOQUE && produto->quantidade == 15);
    CONFERE(produto_saida(produto, -1) == RES_INVALIDO);
    CONFERE(produto_saida(produto, 11) == RES_OK && produto_estoque_baixo(produto));
    CONFERE(produto_saida(produto, 4) == RES_OK && produto->quantidade == 0);
    free(produto); /* O nó ainda não foi entregue a uma lista. */
}

/* Exercita lista ordenada e filtros; sem parâmetros ou retorno. */
static void testar_estoque(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);
    CONFERE(estoque.inicio == NULL && estoque.tamanho == 0);
    Produto *meio = criar("B2");
    Produto *fim = criar("C3");
    Produto *inicio = criar("A1");
    CONFERE(estoque_inserir(&estoque, meio) == RES_OK);
    CONFERE(estoque_inserir(&estoque, inicio) == RES_OK);
    CONFERE(estoque_inserir(&estoque, fim) == RES_OK);
    Produto *intermediario = criar("B5");
    CONFERE(estoque_inserir(&estoque, intermediario) == RES_OK);
    CONFERE(meio->proximo == intermediario && intermediario->proximo == fim);
    CONFERE(estoque_remover(&estoque, "B5") == RES_OK);
    CONFERE(estoque.inicio == inicio && inicio->proximo == meio && meio->proximo == fim);
    CONFERE(fim->proximo == NULL && estoque.tamanho == 3);
    Produto *duplicado = criar("B2");
    CONFERE(estoque_inserir(&estoque, duplicado) == RES_DUPLICADO);
    CONFERE(duplicado->proximo == NULL && estoque.tamanho == 3);
    free(duplicado); /* Inserção recusada: o chamador continua dono. */
    CONFERE(estoque_buscar(&estoque, "B2") == meio);
    CONFERE(estoque_buscar(&estoque, "A0") == NULL);
    CONFERE(estoque_buscar(&estoque, "Z9") == NULL);
    CONFERE(filtro_todos(meio, NULL));
    CONFERE(filtro_busca(meio, "cAf"));
    CONFERE(filtro_busca(meio, "b2"));
    CONFERE(filtro_busca(meio, "") && filtro_busca(meio, NULL));
    CONFERE(!filtro_busca(meio, "cafeteria"));
    CONFERE(produto_atualizar(meio, "Café", 250, 2) == RES_OK);
    CONFERE(filtro_busca(meio, "CAFé") && !filtro_busca(meio, "CAFÉ"));
    CONFERE(!filtro_estoque_baixo(meio, NULL));
    CONFERE(estoque_valor_total(&estoque) == 7500 && estoque_contar_baixo(&estoque) == 0);
    meio->quantidade = 2;
    CONFERE(filtro_estoque_baixo(meio, NULL) && estoque_contar_baixo(&estoque) == 1);
    CONFERE(estoque_remover(&estoque, "B2") == RES_OK && inicio->proximo == fim);
    CONFERE(estoque_remover(&estoque, "A1") == RES_OK && estoque.inicio == fim);
    CONFERE(estoque_remover(&estoque, "C3") == RES_OK && estoque.inicio == NULL);
    CONFERE(estoque_remover(&estoque, "C3") == RES_NAO_ENCONTRADO);
    CONFERE(estoque.tamanho == 0);
    CONFERE(estoque_inserir(&estoque, criar("D4")) == RES_OK);
    estoque_liberar(&estoque);
    CONFERE(estoque.inicio == NULL && estoque.tamanho == 0);
    estoque_liberar(&estoque); /* Liberar a lista vazia também é válido. */
}

/* Verifica referências, limites e remoções no carrinho; sem entrada ou retorno. */
static void testar_carrinho(void)
{
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);
    Produto *primeiro = criar("A1");
    Produto *segundo = criar("B2");
    Produto copia = *primeiro; /* Mesmo código, endereço diferente. */
    CONFERE(carrinho_vazio(&carrinho));
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 2) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 1) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 3) == RES_OK);
    CONFERE(carrinho.inicio->produto == primeiro && carrinho.inicio->quantidade == 5);
    CONFERE(carrinho.inicio->proximo->produto == segundo);
    CONFERE(carrinho_contem(&carrinho, primeiro) && !carrinho_contem(&carrinho, &copia));
    CONFERE(carrinho_total_centavos(&carrinho) == 1500);
    CONFERE(carrinho_total_unidades(&carrinho) == 6);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 6) == RES_SEM_ESTOQUE);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 0) == RES_INVALIDO);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, -1) == RES_INVALIDO);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, INT_MAX) == RES_INVALIDO);
    CONFERE(carrinho_alterar(&carrinho, "A1", 11) == RES_SEM_ESTOQUE);
    CONFERE(carrinho_alterar(&carrinho, "A1", -1) == RES_INVALIDO);
    CONFERE(carrinho_alterar(&carrinho, "X", 1) == RES_NAO_ENCONTRADO);
    CONFERE(carrinho_alterar(&carrinho, "A1", 10) == RES_OK);
    CONFERE(primeiro->quantidade == 10); /* Carrinho ainda não baixa estoque. */
    CONFERE(produto_atualizar(primeiro, "Cafe novo", 300, 2) == RES_OK);
    CONFERE(carrinho_total_centavos(&carrinho) == 3250);
    CONFERE(carrinho_alterar(&carrinho, "A1", 0) == RES_OK);
    CONFERE(!carrinho_contem(&carrinho, primeiro) && carrinho.inicio->produto == segundo);
    CONFERE(carrinho_remover(&carrinho, "B2") == RES_OK && carrinho_vazio(&carrinho));
    CONFERE(carrinho_remover(&carrinho, "B2") == RES_NAO_ENCONTRADO);
    primeiro->quantidade = 10000;
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 999) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 1) == RES_INVALIDO);
    CONFERE(carrinho_alterar(&carrinho, "A1", 1000) == RES_INVALIDO);
    carrinho_esvaziar(&carrinho);
    CONFERE(carrinho_vazio(&carrinho) && primeiro->quantidade == 10000);
    carrinho_esvaziar(&carrinho);
    free(primeiro); /* Fora de estoque, estes nós são dos próprios testes. */
    free(segundo);
}

/* Confere limite de soma, incluindo preço alterado; sem parâmetros ou retorno. */
static void testar_limite_total(void)
{
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);
    Produto *primeiro = criar("A1");
    Produto *segundo = criar("B2");
    Produto *terceiro = criar("C3");
    primeiro->quantidade = segundo->quantidade = terceiro->quantidade = 999;
    primeiro->preco_centavos = segundo->preco_centavos = PRECO_MAXIMO;
    terceiro->preco_centavos = PRECO_MAXIMO;
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 999) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 999) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, terceiro, 150) == RES_INVALIDO);
    CONFERE(carrinho_buscar(&carrinho, "C3") == NULL);
    CONFERE(carrinho_adicionar(&carrinho, terceiro, 149) == RES_OK);
    CONFERE(carrinho_total_centavos(&carrinho) == 2147000000);
    CONFERE(carrinho_adicionar(&carrinho, terceiro, 1) == RES_INVALIDO);
    CONFERE(carrinho_alterar(&carrinho, "C3", 150) == RES_INVALIDO);
    CONFERE(carrinho_buscar(&carrinho, "C3")->quantidade == 149);
    CONFERE(carrinho_remover(&carrinho, "B2") == RES_OK);
    CONFERE(carrinho.inicio->proximo->produto == terceiro); /* Remoção do meio. */
    CONFERE(carrinho_remover(&carrinho, "C3") == RES_OK);
    CONFERE(carrinho.inicio->proximo == NULL); /* Remoção do fim. */
    carrinho_esvaziar(&carrinho);
    terceiro->preco_centavos = 1;
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 999) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 999) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, terceiro, 999) == RES_OK);
    CONFERE(produto_atualizar(terceiro, "Preco maior", PRECO_MAXIMO, 0) == RES_OK);
    CONFERE(carrinho_total_centavos(&carrinho) == INT_MAX);
    CONFERE(carrinho_alterar(&carrinho, "C3", 149) == RES_OK);
    CONFERE(carrinho_total_centavos(&carrinho) == 2147000000);
    carrinho_esvaziar(&carrinho);
    free(primeiro);
    free(segundo);
    free(terceiro);
}

/* Exercita conversão, cópia histórica, LIFO e guloso; sem entrada ou retorno. */
static void testar_vendas(void)
{
    FormaPagamento forma = PAGAMENTO_PIX;
    CONFERE(forma_pagamento_de_texto("dinheiro", &forma) == RES_OK && forma == PAGAMENTO_DINHEIRO);
    CONFERE(forma_pagamento_de_texto("cartao", &forma) == RES_OK && forma == PAGAMENTO_CARTAO);
    CONFERE(forma_pagamento_de_texto("pix", &forma) == RES_OK && forma == PAGAMENTO_PIX);
    CONFERE(forma_pagamento_de_texto("cheque", &forma) == RES_INVALIDO && forma == PAGAMENTO_PIX);
    CONFERE(forma_pagamento_de_texto(NULL, &forma) == RES_INVALIDO);
    CONFERE(forma_pagamento_de_texto("pix", NULL) == RES_INVALIDO);
    CONFERE(strcmp(forma_pagamento_texto(PAGAMENTO_DINHEIRO), "dinheiro") == 0);
    CONFERE(strcmp(forma_pagamento_texto(PAGAMENTO_CARTAO), "cartao") == 0);
    CONFERE(strcmp(forma_pagamento_texto(PAGAMENTO_PIX), "pix") == 0);
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);
    Produto *produto = criar("A1");
    CONFERE(carrinho_adicionar(&carrinho, produto, 2) == RES_OK);
    PilhaVendas pilha;
    pilha_iniciar(&pilha);
    CONFERE(pilha_topo(&pilha) == NULL && pilha.proximo_id == 1);
    Venda *primeira = venda_criar(pilha.proximo_id, &carrinho, PAGAMENTO_DINHEIRO, 1000);
    CONFERE(primeira != NULL && primeira->qtd_itens == 1);
    CONFERE(primeira->total_centavos == 500 && primeira->troco_centavos == 500);
    CONFERE(primeira->id == 1 && primeira->data > 0 && primeira->abaixo == NULL);
    pilha_empilhar(&pilha, primeira);
    CONFERE(pilha.proximo_id == 2);
    CONFERE(produto_atualizar(produto, "Novo", 400, 2) == RES_OK);
    CONFERE(strcmp(primeira->itens[0].nome, "Cafe") == 0);
    CONFERE(strcmp(primeira->itens[0].codigo, "A1") == 0);
    CONFERE(primeira->itens[0].preco_centavos == 250 && primeira->itens[0].quantidade == 2);
    Venda *segunda = venda_criar(pilha.proximo_id, &carrinho, PAGAMENTO_CARTAO, 0);
    CONFERE(segunda != NULL && segunda->total_centavos == 800);
    CONFERE(segunda->recebido_centavos == 800 && segunda->troco_centavos == 0);
    pilha_empilhar(&pilha, segunda);
    CONFERE(pilha_topo(&pilha) == segunda && segunda->abaixo == primeira);
    CONFERE(pilha.tamanho == 2 && pilha.proximo_id == 3 && pilha_total_vendido(&pilha) == 1300);
    carrinho_esvaziar(&carrinho);
    free(produto); /* As vendas continuam válidas sem o produto original. */
    CONFERE(primeira->itens[0].preco_centavos == 250);
    pilha_liberar(&pilha);
    CONFERE(pilha.topo == NULL && pilha.tamanho == 0 && pilha.proximo_id == 1);
    pilha_liberar(&pilha);
    int quantidades[QTD_VALORES_TROCO];
    const int esperados[] = {20000, 10000, 5000, 2000, 1000, 500, 200, 100, 50, 25, 10, 5, 1};
    troco_decompor(38891, quantidades);
    int soma = 0;
    for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
        CONFERE(VALORES_TROCO[i] == esperados[i] && quantidades[i] == 1);
        soma += VALORES_TROCO[i] * quantidades[i];
    }
    CONFERE(soma == 38891);
    troco_decompor(0, quantidades);
    for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
        CONFERE(quantidades[i] == 0);
    }
    troco_decompor(603, quantidades);
    CONFERE(quantidades[5] == 1 && quantidades[7] == 1 && quantidades[12] == 3);
}

/* Confere retenção e cópia da fila após várias voltas; sem entrada ou retorno. */
static void testar_movimentos(void)
{
    FilaMovimentos fila;
    fila_iniciar(&fila);
    CONFERE(fila.inicio == 0 && fila.quantidade == 0);
    CONFERE(fila_obter_recente(&fila, 0) == NULL);
    Produto *produto = criar("A1");
    for (int i = 1; i <= 123; ++i) {
        fila_registrar(&fila, MOV_ENTRADA, produto, i);
    }
    CONFERE(fila.quantidade == 50 && fila.inicio == 23);
    for (int i = 0; i < 50; ++i) {
        const Movimento *movimento = fila_obter_recente(&fila, i);
        CONFERE(movimento != NULL && movimento->quantidade == 123 - i);
        CONFERE(movimento->tipo == MOV_ENTRADA && movimento->data > 0);
    }
    CONFERE(fila_obter_recente(&fila, -1) == NULL && fila_obter_recente(&fila, 50) == NULL);
    CONFERE(produto_atualizar(produto, "Alterado", 1, 0) == RES_OK);
    free(produto); /* O registro deve guardar cópia, sem referência pendurada. */
    CONFERE(strcmp(fila_obter_recente(&fila, 0)->nome, "Cafe") == 0);
    CONFERE(strcmp(fila_obter_recente(&fila, 0)->codigo, "A1") == 0);
    const char *nomes[] = {"cadastro", "entrada", "saida", "venda", "remocao"};
    for (int i = MOV_CADASTRO; i <= MOV_REMOCAO; ++i) {
        CONFERE(strcmp(tipo_movimento_texto((TipoMovimento)i), nomes[i]) == 0);
    }
}

/* Confere os quatro passos e ausência de baixa em erro; sem entrada ou retorno. */
static void testar_caixa(void)
{
    Carrinho carrinho;
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    carrinho_iniciar(&carrinho);
    pilha_iniciar(&vendas);
    fila_iniciar(&movimentos);
    const Venda *criada = NULL;
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 0, &criada) == RES_CARRINHO_VAZIO);
    CONFERE(criada == NULL && vendas.tamanho == 0 && movimentos.quantidade == 0);
    Produto *primeiro = criar("A1");
    Produto *segundo = criar("B2");
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 2) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 3) == RES_OK);
    segundo->quantidade = 2; /* Simula saída de estoque depois da inclusão. */
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 0, &criada) == RES_SEM_ESTOQUE);
    CONFERE(primeiro->quantidade == 10 && segundo->quantidade == 2);
    CONFERE(criada == NULL && vendas.tamanho == 0 && movimentos.quantidade == 0);
    CONFERE(carrinho_total_unidades(&carrinho) == 5);
    segundo->quantidade = 10;
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 1249, &criada) == RES_PAGAMENTO_INSUFICIENTE);
    CONFERE(primeiro->quantidade == 10 && segundo->quantidade == 10);
    CONFERE(criada == NULL && vendas.tamanho == 0 && movimentos.quantidade == 0);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            (FormaPagamento)99, 2000, &criada) == RES_INVALIDO);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 2000, &criada) == RES_OK);
    CONFERE(criada == vendas.topo && criada->id == 1 && criada->qtd_itens == 2);
    CONFERE(criada->total_centavos == 1250 && criada->recebido_centavos == 2000);
    CONFERE(criada->troco_centavos == 750 && carrinho_vazio(&carrinho));
    CONFERE(primeiro->quantidade == 8 && segundo->quantidade == 7);
    CONFERE(vendas.tamanho == 1 && movimentos.quantidade == 2);
    const Movimento *recente = fila_obter_recente(&movimentos, 0);
    CONFERE(recente->tipo == MOV_VENDA && recente->quantidade == 3);
    CONFERE(strcmp(recente->codigo, "B2") == 0);
    CONFERE(fila_obter_recente(&movimentos, 1)->quantidade == 2);
    CONFERE(carrinho_adicionar(&carrinho, primeiro, 1) == RES_OK);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_PIX, -100, &criada) == RES_OK);
    CONFERE(criada->id == 2 && criada->recebido_centavos == 250 && criada->troco_centavos == 0);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 1) == RES_OK);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_CARTAO, INT_MAX, &criada) == RES_OK);
    CONFERE(criada->id == 3 && criada->recebido_centavos == 250 && criada->troco_centavos == 0);
    CONFERE(carrinho_adicionar(&carrinho, segundo, 1) == RES_OK);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, 250, &criada) == RES_OK);
    CONFERE(criada->troco_centavos == 0 && pilha_total_vendido(&vendas) == 2000);
    CONFERE(vendas.topo->abaixo->id == 3 && vendas.topo->abaixo->abaixo->id == 2);
    free(primeiro);
    free(segundo);
    pilha_liberar(&vendas);
}

/* Revalida soma após mudança de preços e aceita INT_MAX exato; sem entrada/retorno. */
static void testar_caixa_limite(void)
{
    Carrinho carrinho;
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    carrinho_iniciar(&carrinho);
    pilha_iniciar(&vendas);
    fila_iniciar(&movimentos);
    Produto *produtos[] = {criar("A1"), criar("B2"), criar("C3"), criar("D4")};
    for (int i = 0; i < 3; ++i) {
        produtos[i]->quantidade = 999;
        CONFERE(carrinho_adicionar(&carrinho, produtos[i], 999) == RES_OK);
        CONFERE(produto_atualizar(produtos[i], "Preco maior", PRECO_MAXIMO, 0) == RES_OK);
    }
    const Venda *criada = NULL;
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, INT_MAX, &criada) == RES_INVALIDO);
    CONFERE(criada == NULL && vendas.tamanho == 0 && movimentos.quantidade == 0);
    CONFERE(carrinho_total_unidades(&carrinho) == 2997);
    for (int i = 0; i < 3; ++i) {
        CONFERE(produtos[i]->quantidade == 999);
    }
    CONFERE(carrinho_alterar(&carrinho, "C3", 149) == RES_OK);
    CONFERE(produto_atualizar(produtos[3], "Completa limite", 483647, 0) == RES_OK);
    CONFERE(carrinho_adicionar(&carrinho, produtos[3], 1) == RES_OK);
    CONFERE(carrinho_total_centavos(&carrinho) == INT_MAX);
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos,
                            PAGAMENTO_DINHEIRO, INT_MAX, &criada) == RES_OK);
    CONFERE(criada->total_centavos == INT_MAX && criada->troco_centavos == 0);
    CONFERE(carrinho_vazio(&carrinho) && movimentos.quantidade == 4);
    pilha_liberar(&vendas);
    for (int i = 0; i < 4; ++i) {
        free(produtos[i]);
    }
}

/* Confere mensagens para todos os resultados; sem parâmetros nem retorno. */
static void testar_resultados(void)
{
    for (int i = RES_OK; i <= RES_ERRO_ARQUIVO; ++i) {
        CONFERE(strlen(resultado_mensagem((Resultado)i)) > 0);
        CONFERE(strcmp(resultado_mensagem((Resultado)i), "Resultado desconhecido") != 0);
    }
    CONFERE(strcmp(resultado_mensagem((Resultado)99), "Resultado desconhecido") == 0);
}

/* Executa os cenários e devolve sucesso ao sistema operacional. */
int main(void)
{
    testar_produto();
    testar_estoque();
    testar_carrinho();
    testar_limite_total();
    testar_vendas();
    testar_movimentos();
    testar_caixa();
    testar_caixa_limite();
    testar_resultados();
    printf("Modelos: %d verificacoes passaram.\n", verificacoes);
    return EXIT_SUCCESS;
}
