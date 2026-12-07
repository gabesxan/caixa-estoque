/* carrinho.c — lista de itens que emprestam ponteiros do estoque.
 * Libera apenas ItemCarrinho, nunca os produtos apontados pelos itens. */
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "carrinho.h"

/* Inicializa o carrinho recebido como vazio; não retorna valor. */
void carrinho_iniciar(Carrinho *carrinho)
{
    carrinho->inicio = NULL; /* Nenhum item foi passado no caixa. */
}

/* Busca um código no carrinho; devolve o endereço do item ou NULL. */
ItemCarrinho *carrinho_buscar(const Carrinho *carrinho, const char *codigo)
{
    for (ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (strcmp(item->produto->codigo, codigo) == 0) {
            return item;
        }
    }
    return NULL;
}

/* Simula substituir a quantidade de alvo (NULL = item novo); devolve 1
 * se o total couber em int. preco_novo só é usado para um item novo. */
static int total_cabe(const Carrinho *carrinho, const ItemCarrinho *alvo,
                     int nova_quantidade, int preco_novo)
{
    long long total = alvo == NULL ? (long long)nova_quantidade * preco_novo : 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        int quantidade = item == alvo ? nova_quantidade : item->quantidade;
        total += (long long)quantidade * item->produto->preco_centavos;
        if (total > INT_MAX) {
            return 0; /* Overflow de int com sinal é comportamento indefinido em C. */
        }
    }
    return total <= INT_MAX;
}

/* Adiciona unidades positivas do produto, somando repetições; retorna erro
 * de limite/estoque/memória sem modificar o carrinho em caso de falha. */
Resultado carrinho_adicionar(Carrinho *carrinho, Produto *produto, int quantidade)
{
    if (produto == NULL || quantidade <= 0 || quantidade > QUANTIDADE_MAXIMA_ITEM) {
        return RES_INVALIDO;
    }
    ItemCarrinho *existente = carrinho_buscar(carrinho, produto->codigo);
    if (existente != NULL) {
        if (quantidade > QUANTIDADE_MAXIMA_ITEM - existente->quantidade) {
            return RES_INVALIDO;
        }
        return carrinho_alterar(carrinho, produto->codigo, existente->quantidade + quantidade);
    }
    if (quantidade > produto->quantidade) {
        return RES_SEM_ESTOQUE;
    }
    if (!total_cabe(carrinho, NULL, quantidade, produto->preco_centavos)) {
        return RES_INVALIDO;
    }
    ItemCarrinho *novo = malloc(sizeof *novo);
    if (novo == NULL) {
        return RES_SEM_MEMORIA;
    }
    novo->produto = produto; /* Empresta o endereço; não copia nem assume posse. */
    novo->quantidade = quantidade;
    novo->proximo = NULL;
    ItemCarrinho **fim = &carrinho->inicio;
    while (*fim != NULL) {
        fim = &(*fim)->proximo; /* Procura o último elo vazio. */
    }
    *fim = novo; /* Insere depois de todos os itens anteriores. */
    return RES_OK;
}

/* Troca quantidade do código, ou remove se zero; retorna resultado da operação. */
Resultado carrinho_alterar(Carrinho *carrinho, const char *codigo, int nova_quantidade)
{
    if (nova_quantidade < 0 || nova_quantidade > QUANTIDADE_MAXIMA_ITEM) {
        return RES_INVALIDO;
    }
    ItemCarrinho *item = carrinho_buscar(carrinho, codigo);
    if (item == NULL) {
        return RES_NAO_ENCONTRADO;
    }
    if (nova_quantidade == 0) {
        return carrinho_remover(carrinho, codigo);
    }
    if (nova_quantidade > item->produto->quantidade) {
        return RES_SEM_ESTOQUE;
    }
    if (!total_cabe(carrinho, item, nova_quantidade, 0)) {
        return RES_INVALIDO;
    }
    item->quantidade = nova_quantidade;
    return RES_OK;
}

/* Remove o código e libera somente seu item; retorna não encontrado se ausente. */
Resultado carrinho_remover(Carrinho *carrinho, const char *codigo)
{
    ItemCarrinho **elo = &carrinho->inicio;
    while (*elo != NULL && strcmp((*elo)->produto->codigo, codigo) != 0) {
        elo = &(*elo)->proximo;
    }
    if (*elo == NULL) {
        return RES_NAO_ENCONTRADO;
    }
    ItemCarrinho *removido = *elo;
    *elo = removido->proximo; /* Desliga o item preservando o resto da lista. */
    free(removido); /* O produto permanece no estoque. */
    return RES_OK;
}

/* Compara endereços do produto recebido; retorna 1 se estiver referenciado. */
int carrinho_contem(const Carrinho *carrinho, const Produto *produto)
{
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (item->produto == produto) { /* Identidade é endereço, não código. */
            return 1;
        }
    }
    return 0;
}

/* Recebe carrinho; retorna 1 se o primeiro elo for vazio. */
int carrinho_vazio(const Carrinho *carrinho)
{
    return carrinho->inicio == NULL;
}

/* Soma preços atuais do carrinho; satura em INT_MAX se uma atualização
 * de preço excedeu o limite. Overflow de int com sinal é indefinido em C. */
int carrinho_total_centavos(const Carrinho *carrinho)
{
    long long total = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        total += (long long)item->produto->preco_centavos * item->quantidade;
        if (total > INT_MAX) {
            return INT_MAX;
        }
    }
    return (int)total;
}

/* Soma unidades do carrinho recebido; retorna o número de unidades. */
int carrinho_total_unidades(const Carrinho *carrinho)
{
    int total = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        total += item->quantidade;
    }
    return total;
}

/* Libera todos os itens do carrinho recebido, preservando produtos; sem retorno. */
void carrinho_esvaziar(Carrinho *carrinho)
{
    ItemCarrinho *item = carrinho->inicio;
    while (item != NULL) {
        ItemCarrinho *proximo = item->proximo; /* Salva antes de liberar o item. */
        free(item);
        item = proximo;
    }
    carrinho_iniciar(carrinho);
}
