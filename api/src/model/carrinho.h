/*
 * carrinho.h — MODEL do carrinho do caixa de autoatendimento.
 *
 * Estrutura de dados: LISTA SIMPLESMENTE ENCADEADA, na ordem em que os
 * itens foram passados no caixa (insere no fim).
 *
 * Ponto importante sobre PONTEIROS: o item NÃO copia o produto. Ele guarda
 * um ponteiro para o nó que já está na lista do estoque:
 *
 *   Carrinho.inicio -> [item: produto=*, qtd=2] -> NULL
 *                                    |
 *                                    v
 *   Estoque.inicio  -> [7891|Água] -> [7892|Café] -> NULL
 *
 * Assim, se o preço mudar no estoque, o carrinho já vê o preço novo.
 * O cuidado: o produto não pode ser removido do estoque enquanto estiver
 * no carrinho, senão o ponteiro ficaria "pendurado" (dangling pointer).
 * Por isso existe carrinho_contem().
 */
#ifndef CARRINHO_H
#define CARRINHO_H

#include "produto.h"

#define QUANTIDADE_MAXIMA_ITEM 999

typedef struct ItemCarrinho {
    Produto *produto;              /* aponta para o produto do estoque */
    int quantidade;                /* unidades desse produto na compra */
    struct ItemCarrinho *proximo;  /* próximo item, ou NULL            */
} ItemCarrinho;

typedef struct {
    ItemCarrinho *inicio;          /* primeiro item passado no caixa   */
} Carrinho;

void carrinho_iniciar(Carrinho *carrinho);

/* Procura o item pelo código do produto. NULL se não estiver no carrinho. */
ItemCarrinho *carrinho_buscar(const Carrinho *carrinho, const char *codigo);

/* Adiciona "quantidade" unidades. Se o produto já está no carrinho, soma.
 * Não deixa passar do que existe em estoque (RES_SEM_ESTOQUE). */
Resultado carrinho_adicionar(Carrinho *carrinho, Produto *produto,
                             int quantidade);

/* Troca a quantidade do item. Quantidade 0 remove o item. */
Resultado carrinho_alterar(Carrinho *carrinho, const char *codigo,
                           int nova_quantidade);

/* Remove o item e libera o nó (o produto do estoque continua intacto). */
Resultado carrinho_remover(Carrinho *carrinho, const char *codigo);

/* 1 se algum item aponta para esse produto (compara ENDEREÇOS). */
int carrinho_contem(const Carrinho *carrinho, const Produto *produto);

int carrinho_vazio(const Carrinho *carrinho);
int carrinho_total_centavos(const Carrinho *carrinho);
int carrinho_total_unidades(const Carrinho *carrinho);

/* Libera todos os itens (cancelar compra ou depois do pagamento). */
void carrinho_esvaziar(Carrinho *carrinho);

#endif /* CARRINHO_H */
