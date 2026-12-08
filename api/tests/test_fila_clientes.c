/* test_fila_clientes.c — fila de clientes FIFO (lista encadeada dinâmica).
 *
 * Cobre: fila vazia, ordem FIFO (o primeiro a entrar é o primeiro a ser
 * chamado), chamar com a fila vazia, consulta do próximo sem remover,
 * senhas sequenciais, nome inválido e liberação de clientes com carrinho. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/fila_clientes.h"

static int verificacoes;
/* Avalia uma vez e mostra linha/expressão em falha; não depende de NDEBUG. */
#define CONFERE(e) do { ++verificacoes; if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Fila recém-criada: vazia, tamanho 0, sem próximo e chamar devolve NULL. */
static void testar_fila_vazia(void)
{
    FilaClientes fila;
    fila_clientes_iniciar(&fila);
    CONFERE(fila_clientes_vazia(&fila));
    CONFERE(fila_clientes_tamanho(&fila) == 0);
    CONFERE(fila_clientes_proximo(&fila) == NULL);
    CONFERE(fila_clientes_chamar(&fila) == NULL); /* dequeue na fila vazia */
    CONFERE(fila.inicio == NULL && fila.fim == NULL);
    fila_clientes_liberar(&fila); /* liberar fila vazia não pode quebrar */
    CONFERE(fila_clientes_vazia(&fila));
}

/* Três clientes entram e saem na MESMA ordem; senhas 1, 2, 3. */
static void testar_ordem_fifo(void)
{
    FilaClientes fila;
    fila_clientes_iniciar(&fila);
    const Cliente *entrou = NULL;
    CONFERE(fila_clientes_entrar(&fila, "Maria", &entrou) == RES_OK);
    CONFERE(entrou != NULL && entrou->senha == 1 && strcmp(entrou->nome, "Maria") == 0);
    CONFERE(carrinho_vazio(&entrou->carrinho)); /* cada cliente tem carrinho próprio */
    CONFERE(fila_clientes_entrar(&fila, "Joao", NULL) == RES_OK);
    CONFERE(fila_clientes_entrar(&fila, "Ana", &entrou) == RES_OK);
    CONFERE(entrou->senha == 3);
    CONFERE(!fila_clientes_vazia(&fila) && fila_clientes_tamanho(&fila) == 3);
    CONFERE(strcmp(fila.fim->nome, "Ana") == 0); /* enqueue no fim */

    /* Consultar o próximo (front) não remove. */
    CONFERE(strcmp(fila_clientes_proximo(&fila)->nome, "Maria") == 0);
    CONFERE(fila_clientes_tamanho(&fila) == 3);

    Cliente *c = fila_clientes_chamar(&fila);
    CONFERE(c != NULL && strcmp(c->nome, "Maria") == 0 && c->senha == 1 && c->proximo == NULL);
    cliente_liberar(c);
    c = fila_clientes_chamar(&fila);
    CONFERE(c != NULL && strcmp(c->nome, "Joao") == 0 && c->senha == 2);
    cliente_liberar(c);
    CONFERE(fila_clientes_tamanho(&fila) == 1 && fila.inicio == fila.fim);
    c = fila_clientes_chamar(&fila);
    CONFERE(c != NULL && strcmp(c->nome, "Ana") == 0);
    cliente_liberar(c);

    /* Esvaziou: inicio e fim voltam a NULL e chamar de novo devolve NULL. */
    CONFERE(fila_clientes_vazia(&fila) && fila.inicio == NULL && fila.fim == NULL);
    CONFERE(fila_clientes_chamar(&fila) == NULL);

    /* Depois de esvaziar, o enqueue volta a funcionar e a senha continua. */
    CONFERE(fila_clientes_entrar(&fila, "Pedro", &entrou) == RES_OK && entrou->senha == 4);
    CONFERE(fila.inicio == fila.fim);
    fila_clientes_liberar(&fila);
    CONFERE(fila_clientes_vazia(&fila));
}

/* Nome vazio, NULL ou longo demais é recusado sem mexer na fila. */
static void testar_nome_invalido(void)
{
    FilaClientes fila;
    fila_clientes_iniciar(&fila);
    char longo[TAM_NOME_CLIENTE + 5];
    memset(longo, 'x', sizeof longo - 1);
    longo[sizeof longo - 1] = '\0';
    CONFERE(fila_clientes_entrar(&fila, "", NULL) == RES_INVALIDO);
    CONFERE(fila_clientes_entrar(&fila, NULL, NULL) == RES_INVALIDO);
    CONFERE(fila_clientes_entrar(&fila, longo, NULL) == RES_INVALIDO);
    CONFERE(fila_clientes_vazia(&fila) && fila.proxima_senha == 1);
}

/* Liberar a fila libera também os itens dos carrinhos (sanitize confere). */
static void testar_liberar_com_carrinho(void)
{
    Produto *pao = produto_criar("PAO1", "Pao", 100, 10, 1);
    CONFERE(pao != NULL);
    FilaClientes fila;
    fila_clientes_iniciar(&fila);
    CONFERE(fila_clientes_entrar(&fila, "Maria", NULL) == RES_OK);
    CONFERE(fila_clientes_entrar(&fila, "Joao", NULL) == RES_OK);
    CONFERE(carrinho_adicionar(&fila.inicio->carrinho, pao, 2) == RES_OK);
    CONFERE(carrinho_adicionar(&fila.fim->carrinho, pao, 1) == RES_OK);
    fila_clientes_liberar(&fila);
    CONFERE(fila_clientes_vazia(&fila) && fila_clientes_tamanho(&fila) == 0);
    CONFERE(pao->quantidade == 10); /* o produto do estoque não é tocado */
    free(pao);
}

int main(void)
{
    testar_fila_vazia();
    testar_ordem_fifo();
    testar_nome_invalido();
    testar_liberar_com_carrinho();
    printf("test_fila_clientes: OK (%d verificações)\n", verificacoes);
    return 0;
}
