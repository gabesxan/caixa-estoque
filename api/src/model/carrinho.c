/* carrinho.c — lista de itens que emprestam ponteiros do estoque.
 * Libera apenas ItemCarrinho, nunca os produtos apontados pelos itens.
 * Também guarda o chamado de atendente e a liberação +18 de cada item. */
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "carrinho.h"

/* Inicializa o carrinho recebido como vazio; não retorna valor. */
void carrinho_iniciar(Carrinho *carrinho)
{
    carrinho->inicio = NULL; /* Nenhum item foi passado no caixa. */
    carrinho->chamado = CHAMADO_NENHUM; /* Nenhum atendente foi chamado. */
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
    novo->liberado = 0; /* Item novo nunca chega liberado, nem depois de uma liberação. */
    novo->proximo = NULL;
    /* Ponteiro para ponteiro: aponta para o elo (&inicio ou &anterior->proximo)
     * onde o novo nó será ligado, sem caso especial para carrinho vazio. */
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
    /* Ponteiro para ponteiro: permite desligar o primeiro nó ou um nó do meio
     * com a mesma atribuição *elo = removido->proximo. */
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

/* Percorre a lista contando nós; retorna a quantidade de itens. */
int carrinho_contar_itens(const Carrinho *carrinho)
{
    int itens = 0;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        itens++;
    }
    return itens;
}

/* Devolve o ENDEREÇO do ponteiro que aponta para a posição p (o "elo").
 * Com ponteiro para ponteiro, inserir no início e no meio é o mesmo
 * código: na posição 0 o elo é &carrinho->inicio; nas outras, é o campo
 * "proximo" do item anterior. Quem chama já validou 0 <= p <= n. */
static ItemCarrinho **elo_da_posicao(Carrinho *carrinho, int posicao)
{
    /* Ponteiro para ponteiro: permite desligar o primeiro nó ou um nó do meio
     * com a mesma atribuição *elo = removido->proximo. */
    ItemCarrinho **elo = &carrinho->inicio;
    for (int i = 0; i < posicao; i++) {
        elo = &(*elo)->proximo; /* Anda um nó por vez: lista não tem índice. */
    }
    return elo;
}

/* Valida tudo ANTES de alocar; insere um item novo na posição pedida.
 * Retorna RES_OK ou o erro, sem mudar o carrinho em caso de falha. */
Resultado carrinho_inserir_em(Carrinho *carrinho, Produto *produto,
                              int quantidade, int posicao)
{
    if (produto == NULL || quantidade <= 0 || quantidade > QUANTIDADE_MAXIMA_ITEM) {
        return RES_INVALIDO;
    }
    if (posicao < 0 || posicao > carrinho_contar_itens(carrinho)) {
        return RES_INVALIDO; /* Só vale de 0 (início) até n (logo após o último). */
    }
    if (carrinho_buscar(carrinho, produto->codigo) != NULL) {
        return RES_DUPLICADO; /* Um produto, uma posição: buscar/remover por código dependem disso. */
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
    novo->produto = produto; /* Empresta o endereço do nó do estoque. */
    novo->quantidade = quantidade;
    novo->liberado = 0;      /* +18 sempre entra bloqueado. */
    ItemCarrinho **elo = elo_da_posicao(carrinho, posicao);
    novo->proximo = *elo;    /* 1º: o novo aponta para quem estava na posição. */
    *elo = novo;             /* 2º: o anterior (ou o início) passa a apontar para o novo. */
    return RES_OK;
}

/* Desliga o item da posição pedida e libera só o nó do carrinho.
 * Retorna RES_OK ou RES_INVALIDO para posição fora de 0..n-1. */
Resultado carrinho_remover_em(Carrinho *carrinho, int posicao)
{
    if (posicao < 0 || posicao >= carrinho_contar_itens(carrinho)) {
        return RES_INVALIDO;
    }
    ItemCarrinho **elo = elo_da_posicao(carrinho, posicao);
    ItemCarrinho *removido = *elo;
    *elo = removido->proximo; /* O anterior pula o removido: a lista continua ligada. */
    free(removido);           /* Libera o ITEM; o produto fica no estoque. */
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

/* Libera todos os itens do carrinho recebido, preservando produtos, e
 * encerra o chamado (carrinho_iniciar zera os dois); sem retorno. */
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

/* Percorre o carrinho recebido; devolve 1 se algum item +18 não foi liberado.
 * item->produto->restrito_idade segue o ponteiro até o nó do estoque: se o
 * produto virar +18 enquanto está no carrinho, a regra já enxerga. */
int carrinho_pendente_atendente(const Carrinho *carrinho)
{
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (item->produto->restrito_idade && !item->liberado) {
            return 1;
        }
    }
    return 0;
}

/* Abre o chamado com o motivo recebido (ajuda ou idade). Repetir só troca o
 * motivo. Retorno: RES_OK, ou RES_INVALIDO para CHAMADO_NENHUM/valor fora do enum. */
Resultado carrinho_chamar_atendente(Carrinho *carrinho, ChamadoAtendente motivo)
{
    if (motivo != CHAMADO_AJUDA && motivo != CHAMADO_IDADE) {
        return RES_INVALIDO;
    }
    carrinho->chamado = motivo;
    return RES_OK;
}

/* Marca como liberados os itens +18 ainda bloqueados e encerra o chamado.
 * Itens livres não mudam. Retorno: unidades +18 liberadas nesta chamada. */
int carrinho_liberar_atendente(Carrinho *carrinho)
{
    int unidades = 0;
    for (ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        if (item->produto->restrito_idade && !item->liberado) {
            item->liberado = 1; /* Altera o ITEM; o produto do estoque fica igual. */
            unidades += item->quantidade;
        }
    }
    carrinho->chamado = CHAMADO_NENHUM; /* Atendente veio: chamado encerrado. */
    return unidades;
}

/* Converte o texto do formulário no motivo; *motivo só muda em sucesso.
 * Retorno: RES_OK ou RES_INVALIDO. */
Resultado chamado_de_texto(const char *texto, ChamadoAtendente *motivo)
{
    if (strcmp(texto, "ajuda") == 0) { *motivo = CHAMADO_AJUDA; return RES_OK; }
    if (strcmp(texto, "idade") == 0) { *motivo = CHAMADO_IDADE; return RES_OK; }
    return RES_INVALIDO;
}

/* Converte o motivo em texto do contrato; NULL quando não há chamado. */
const char *chamado_texto(ChamadoAtendente motivo)
{
    switch (motivo) {
    case CHAMADO_AJUDA: return "ajuda";
    case CHAMADO_IDADE: return "idade";
    case CHAMADO_NENHUM: default: return NULL;
    }
}
