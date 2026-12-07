/* venda.c — cópias imutáveis das compras, pilha LIFO e troco guloso.
 * Cada venda possui seu vetor de itens; a pilha possui todas as vendas. */
#include <stdlib.h>
#include <string.h>
#include "venda.h"

const int VALORES_TROCO[QTD_VALORES_TROCO] = {
    20000, 10000, 5000, 2000, 1000, 500, 200, 100, 50, 25, 10, 5, 1
};

/* Converte texto exato para forma; retorna RES_INVALIDO sem alterar em falha. */
Resultado forma_pagamento_de_texto(const char *texto, FormaPagamento *forma)
{
    if (texto == NULL || forma == NULL) {
        return RES_INVALIDO;
    }
    if (strcmp(texto, "dinheiro") == 0) {
        *forma = PAGAMENTO_DINHEIRO;
    } else if (strcmp(texto, "cartao") == 0) {
        *forma = PAGAMENTO_CARTAO;
    } else if (strcmp(texto, "pix") == 0) {
        *forma = PAGAMENTO_PIX;
    } else {
        return RES_INVALIDO;
    }
    return RES_OK;
}

/* Converte forma em texto; devolve "desconhecida" para enum inválido. */
const char *forma_pagamento_texto(FormaPagamento forma)
{
    switch (forma) {
    case PAGAMENTO_DINHEIRO: return "dinheiro";
    case PAGAMENTO_CARTAO: return "cartao";
    case PAGAMENTO_PIX: return "pix";
    default: return "desconhecida";
    }
}

/* Recebe compra já validada pelo caixa e seu id; devolve cópia alocada
 * ou NULL se faltar memória. O chamador entrega a venda à pilha. */
Venda *venda_criar(int id, const Carrinho *carrinho, FormaPagamento forma,
                   int recebido_centavos)
{
    Venda *venda = malloc(sizeof *venda);
    if (venda == NULL) {
        return NULL;
    }
    venda->qtd_itens = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        ++venda->qtd_itens;
    }
    venda->itens = NULL; /* Venda vazia não precisa de vetor alocado. */
    if (venda->qtd_itens > 0) {
        venda->itens = malloc((size_t)venda->qtd_itens * sizeof *venda->itens);
        if (venda->itens == NULL) {
            free(venda); /* Falha da segunda alocação não pode vazar a primeira. */
            return NULL;
        }
    }
    int indice = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        ItemVenda *copia = &venda->itens[indice++]; /* Endereço de uma posição do vetor. */
        strcpy(copia->codigo, item->produto->codigo);
        strcpy(copia->nome, item->produto->nome);
        copia->preco_centavos = item->produto->preco_centavos;
        copia->quantidade = item->quantidade;
    }
    venda->id = id;
    venda->data = time(NULL);
    venda->total_centavos = carrinho_total_centavos(carrinho);
    venda->forma = forma;
    venda->recebido_centavos = forma == PAGAMENTO_DINHEIRO ? recebido_centavos : venda->total_centavos;
    venda->troco_centavos = venda->recebido_centavos - venda->total_centavos;
    venda->abaixo = NULL; /* Ainda não está ligada à pilha. */
    return venda;
}

/* Inicializa a pilha recebida, com primeiro id 1; não retorna valor. */
void pilha_iniciar(PilhaVendas *pilha)
{
    pilha->topo = NULL;
    pilha->tamanho = 0;
    pilha->proximo_id = 1;
}

/* Recebe venda alocada e toma posse, colocando-a no topo; sem retorno. */
void pilha_empilhar(PilhaVendas *pilha, Venda *venda)
{
    venda->abaixo = pilha->topo; /* O antigo topo agora fica abaixo. */
    pilha->topo = venda;
    ++pilha->tamanho;
    ++pilha->proximo_id;
}

/* Consulta pilha recebida; retorna topo emprestado, ou NULL se vazia. */
const Venda *pilha_topo(const PilhaVendas *pilha)
{
    return pilha->topo;
}

/* Soma totais históricos da pilha recebida; devolve centavos em long long. */
long long pilha_total_vendido(const PilhaVendas *pilha)
{
    long long total = 0;
    for (const Venda *venda = pilha->topo; venda != NULL; venda = venda->abaixo) {
        total += venda->total_centavos;
    }
    return total;
}

/* Libera vetores e nós da pilha recebida e reinicializa a pilha; sem retorno. */
void pilha_liberar(PilhaVendas *pilha)
{
    Venda *venda = pilha->topo;
    while (venda != NULL) {
        Venda *abaixo = venda->abaixo; /* Salva antes de liberar a venda atual. */
        free(venda->itens);
        free(venda);
        venda = abaixo;
    }
    pilha_iniciar(pilha);
}

/* Decompõe troco não negativo no vetor recebido; não retorna valor.
 * Divisão pega a maior quantidade possível; resto segue à próxima cédula. */
void troco_decompor(int troco_centavos, int quantidades[QTD_VALORES_TROCO])
{
    if (troco_centavos < 0) {
        troco_centavos = 0;
    }
    for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
        quantidades[i] = troco_centavos / VALORES_TROCO[i];
        troco_centavos %= VALORES_TROCO[i];
    }
}
