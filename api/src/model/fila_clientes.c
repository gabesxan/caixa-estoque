/* fila_clientes.c — fila FIFO encadeada de clientes, com malloc/free.
 * A fila é dona dos nós até fila_clientes_chamar entregar o cliente. */
#include <stdlib.h>
#include <string.h>
#include "fila_clientes.h"

/* Deixa a fila vazia e a numeração de senhas começando em 1; sem retorno. */
void fila_clientes_iniciar(FilaClientes *fila)
{
    fila->inicio = NULL;
    fila->fim = NULL;
    fila->tamanho = 0;
    fila->proxima_senha = 1;
}

/* Valida o nome, aloca o nó e o liga depois do último; retorna Resultado. */
Resultado fila_clientes_entrar(FilaClientes *fila, const char *nome,
                               const Cliente **entrou)
{
    if (nome == NULL || nome[0] == '\0' || strlen(nome) >= TAM_NOME_CLIENTE ||
        strpbrk(nome, "\r\n") != NULL) {
        return RES_INVALIDO;
    }
    Cliente *novo = malloc(sizeof *novo);
    if (novo == NULL) {
        return RES_SEM_MEMORIA;
    }
    strcpy(novo->nome, nome); /* Cabe: o tamanho foi conferido acima. */
    novo->senha = fila->proxima_senha++;
    novo->idade_conferida = 0;
    carrinho_iniciar(&novo->carrinho);
    novo->proximo = NULL; /* Será o último: ninguém atrás dele. */

    if (fila->fim == NULL) {
        fila->inicio = novo;       /* Fila vazia: o novo é o primeiro... */
    } else {
        fila->fim->proximo = novo; /* ...senão, o antigo último aponta para ele. */
    }
    fila->fim = novo;              /* Em ambos os casos ele vira o novo fim. */
    fila->tamanho++;
    if (entrou != NULL) {
        *entrou = novo; /* Parâmetro de saída (**): devolve endereço emprestado; a fila continua dona. */
    }
    return RES_OK;
}

/* Desliga o primeiro nó e entrega a posse a quem chamou; NULL se vazia. */
Cliente *fila_clientes_chamar(FilaClientes *fila)
{
    Cliente *primeiro = fila->inicio;
    if (primeiro == NULL) {
        return NULL;
    }
    fila->inicio = primeiro->proximo; /* O segundo passa a ser o primeiro. */
    if (fila->inicio == NULL) {
        fila->fim = NULL; /* Saiu o último: "fim" não pode apontar para memória entregue. */
    }
    fila->tamanho--;
    primeiro->proximo = NULL; /* Fora da fila, o nó não aponta para ninguém. */
    return primeiro;
}

/* Devolve o primeiro da fila sem alterar nada; NULL se vazia. */
const Cliente *fila_clientes_proximo(const FilaClientes *fila)
{
    return fila->inicio;
}

/* Retorna 1 quando não há primeiro nó. */
int fila_clientes_vazia(const FilaClientes *fila)
{
    return fila->inicio == NULL;
}

/* Retorna o contador mantido por entrar/chamar. */
int fila_clientes_tamanho(const FilaClientes *fila)
{
    return fila->tamanho;
}

/* Libera os itens do carrinho e depois o nó do cliente; aceita NULL. */
void cliente_liberar(Cliente *cliente)
{
    if (cliente == NULL) {
        return;
    }
    carrinho_esvaziar(&cliente->carrinho); /* Itens primeiro: depois do free do nó, o carrinho some. */
    free(cliente);
}

/* Chama e libera um por um até esvaziar; mantém a próxima senha. */
void fila_clientes_liberar(FilaClientes *fila)
{
    Cliente *cliente;
    while ((cliente = fila_clientes_chamar(fila)) != NULL) {
        cliente_liberar(cliente);
    }
}
