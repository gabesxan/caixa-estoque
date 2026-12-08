/* inventario.c — MODEL: passo 1 valida e monta o vetor; passo 2 aplica.
 * Nenhuma função daqui mexe no estoque antes de TODA a lista ser validada. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "inventario.h"

/* Converte só dígitos (sem sinal, sem espaço) em contagem de 0 a
 * QUANTIDADE_MAXIMA. "inicio" e "fim" delimitam o trecho, sem '\0' no fim.
 * Devolve 1 e preenche *saida se válido; 0 se não. */
static int ler_contagem(const char *inicio, const char *fim, int *saida)
{
    if (inicio == fim) return 0; /* contagem vazia, como em "A1:" */
    long valor = 0;
    for (const char *p = inicio; p < fim; ++p) {
        if (*p < '0' || *p > '9') return 0;
        valor = valor * 10 + (*p - '0');
        if (valor > QUANTIDADE_MAXIMA) return 0; /* para antes de estourar long */
    }
    *saida = (int)valor;
    return 1;
}

/* Conta os itens: número de vírgulas + 1. Recebe o texto; devolve a contagem. */
static int contar_itens(const char *contagens)
{
    int itens = 1;
    for (const char *p = contagens; *p != '\0'; ++p) {
        if (*p == ',') ++itens;
    }
    return itens;
}

/* Lê UM item "codigo:contagem" entre "inicio" e "fim" (fim aponta para a
 * vírgula ou para o '\0'), procura o produto e confere repetição contra os
 * itens já lidos. Preenche *item. Devolve RES_OK, RES_INVALIDO ou
 * RES_NAO_ENCONTRADO. */
static Resultado ler_item(const char *inicio, const char *fim, Estoque *estoque,
                          const ItemInventario *lidos, int quantidade_lidos,
                          ItemInventario *item)
{
    /* memchr procura ':' só dentro do trecho deste item. */
    const char *dois_pontos = memchr(inicio, ':', (size_t)(fim - inicio));
    if (dois_pontos == NULL || dois_pontos == inicio) return RES_INVALIDO;
    size_t tamanho_codigo = (size_t)(dois_pontos - inicio); /* aritmética de ponteiros */
    if (tamanho_codigo >= TAM_CODIGO) return RES_INVALIDO;
    char codigo[TAM_CODIGO];
    memcpy(codigo, inicio, tamanho_codigo);
    codigo[tamanho_codigo] = '\0';
    int contagem;
    if (!ler_contagem(dois_pontos + 1, fim, &contagem)) return RES_INVALIDO; /* um 2º ':' também cai aqui */
    Produto *produto = estoque_buscar(estoque, codigo);
    if (produto == NULL) return RES_NAO_ENCONTRADO;
    /* Repetido: compara ENDEREÇOS dos nós, como carrinho_contem. */
    for (int i = 0; i < quantidade_lidos; ++i) {
        if (lidos[i].produto == produto) return RES_INVALIDO;
    }
    item->produto = produto;
    item->contagem = contagem;
    item->saldo_anterior = produto->quantidade; /* foto do saldo ANTES de aplicar */
    return RES_OK;
}

/* Passo 1: valida a lista inteira e monta o vetor. Em qualquer erro, libera
 * o que alocou e devolve o erro; o estoque continua exatamente igual. */
Resultado inventario_preparar(Inventario *inventario, Estoque *estoque,
                              const char *contagens)
{
    inventario->itens = NULL;
    inventario->quantidade = 0;
    if (contagens == NULL || contagens[0] == '\0') return RES_INVALIDO;
    int total = contar_itens(contagens);
    if (total > INVENTARIO_MAXIMO_ITENS) return RES_INVALIDO;
    ItemInventario *itens = malloc((size_t)total * sizeof *itens);
    if (itens == NULL) return RES_SEM_MEMORIA;

    const char *inicio = contagens; /* começo do item atual */
    for (int i = 0; i < total; ++i) {
        const char *fim = strchr(inicio, ',');
        if (fim == NULL) fim = inicio + strlen(inicio); /* último item: vai até o '\0' */
        Resultado resultado = ler_item(inicio, fim, estoque, itens, i, &itens[i]);
        if (resultado != RES_OK) {
            free(itens); /* desiste de TUDO: nenhum produto foi alterado */
            return resultado;
        }
        inicio = fim + 1; /* pula a vírgula; no último item não é mais lido */
    }
    inventario->itens = itens; /* só agora o inventário passa a ser dono do vetor */
    inventario->quantidade = total;
    return RES_OK;
}

/* Recebe um item; devolve contagem - saldo_anterior (negativa = faltou). */
int inventario_diferenca(const ItemInventario *item)
{
    return item->contagem - item->saldo_anterior;
}

/* Percorre o vetor; devolve quantos itens têm diferença diferente de 0. */
int inventario_ajustes(const Inventario *inventario)
{
    int ajustes = 0;
    for (int i = 0; i < inventario->quantidade; ++i) {
        if (inventario_diferenca(&inventario->itens[i]) != 0) ++ajustes;
    }
    return ajustes;
}

/* Passo 2: troca a quantidade de cada produto pela contagem. Não falha,
 * porque tudo já foi validado no passo 1. */
void inventario_aplicar(Inventario *inventario)
{
    for (int i = 0; i < inventario->quantidade; ++i) {
        ItemInventario *item = &inventario->itens[i];
        item->produto->quantidade = item->contagem; /* altera o próprio nó do estoque */
    }
}

/* Libera somente o vetor; os produtos pertencem ao estoque. Sem retorno. */
void inventario_liberar(Inventario *inventario)
{
    free(inventario->itens);
    inventario->itens = NULL;
    inventario->quantidade = 0;
}
