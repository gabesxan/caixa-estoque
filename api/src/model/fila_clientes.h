/*
 * fila_clientes.h — MODEL da fila de clientes esperando o caixa.
 *
 * Estrutura de dados: FILA (FIFO, "first in, first out") DINÂMICA, feita
 * com LISTA SIMPLESMENTE ENCADEADA. Quem chega primeiro é atendido primeiro.
 *
 *              saída (dequeue)                       entrada (enqueue)
 *                    v                                       v
 *   FilaClientes.inicio -> [Maria #1] -> [João #2] -> [Ana #3] -> NULL
 *                                                        ^
 *                                       FilaClientes.fim -+
 *
 * Por que DOIS ponteiros (inicio e fim)?
 *   - chamar (dequeue) tira do INÍCIO: basta avançar "inicio"  -> O(1);
 *   - entrar (enqueue) põe no FIM: com o ponteiro "fim" não é preciso
 *     percorrer a fila para achar o último nó                    -> O(1).
 *   Sem "fim", cada entrada custaria O(n).
 *
 * Cada nó é um Cliente criado com malloc. Ele tem o próprio Carrinho
 * (lista encadeada de itens, veja carrinho.h), então a fila "carrega"
 * as compras de cada pessoa até a vez dela.
 *
 * Posse da memória:
 *   - enquanto está na fila, o Cliente pertence à fila;
 *   - fila_clientes_chamar DESLIGA o nó e passa a posse para quem chamou,
 *     que deve devolver a memória com cliente_liberar.
 */
#ifndef FILA_CLIENTES_H
#define FILA_CLIENTES_H

#include "carrinho.h"

#define TAM_NOME_CLIENTE 40 /* 39 caracteres + '\0' */

typedef struct Cliente {
    char nome[TAM_NOME_CLIENTE];  /* nome chamado no painel do caixa      */
    int senha;                    /* número sequencial: 1, 2, 3...        */
    int idade_conferida;          /* 1 = atendente conferiu o documento;
                                   * vale só para ESTE cliente e some
                                   * quando ele sai (não vaza para outro) */
    Carrinho carrinho;            /* compras deste cliente (lista própria) */
    struct Cliente *proximo;      /* quem está atrás na fila, ou NULL     */
} Cliente;

typedef struct {
    Cliente *inicio;   /* primeiro da fila: o próximo a ser chamado    */
    Cliente *fim;      /* último da fila: onde o próximo cliente entra */
    int tamanho;       /* quantos clientes estão esperando             */
    int proxima_senha; /* senha que o próximo cliente vai receber      */
} FilaClientes;

/* Cria/inicializa a fila vazia: inicio e fim NULL, tamanho 0, senha 1.
 * Parâmetro: fila a iniciar (memória do chamador). Sem retorno. Custo O(1). */
void fila_clientes_iniciar(FilaClientes *fila);

/* ENQUEUE: aloca um Cliente com malloc e o coloca no FIM da fila, com a
 * próxima senha e carrinho vazio. Custo O(1) graças ao ponteiro "fim".
 * Parâmetros: nome (1 a TAM_NOME_CLIENTE-1 bytes, sem quebra de linha);
 *   "entrou" (pode ser NULL) recebe o endereço do cliente criado, para a
 *   tela mostrar a senha. O cliente continua sendo da fila.
 * Retorno: RES_OK, RES_INVALIDO (nome vazio/longo) ou RES_SEM_MEMORIA;
 *   em falha a fila não muda. */
Resultado fila_clientes_entrar(FilaClientes *fila, const char *nome,
                               const Cliente **entrou);

/* DEQUEUE: tira o cliente do INÍCIO da fila e o devolve. Custo O(1).
 * Parâmetro: fila.
 * Retorno: o cliente (com proximo = NULL) ou NULL se a fila estiver vazia.
 *   A partir daqui QUEM CHAMOU é dono do cliente e deve chamar
 *   cliente_liberar quando terminar o atendimento. */
Cliente *fila_clientes_chamar(FilaClientes *fila);

/* FRONT (consulta): mostra quem é o próximo, SEM remover. Custo O(1).
 * Parâmetro: fila. Retorno: ponteiro emprestado para o primeiro cliente
 * (a fila continua dona) ou NULL se vazia. */
const Cliente *fila_clientes_proximo(const FilaClientes *fila);

/* Verifica se a fila está vazia. Custo O(1).
 * Parâmetro: fila. Retorno: 1 se vazia, 0 se há alguém esperando. */
int fila_clientes_vazia(const FilaClientes *fila);

/* Quantos clientes estão esperando. O(1): o tamanho é mantido a cada
 * entrada/saída, sem percorrer a lista. Retorno: tamanho (>= 0). */
int fila_clientes_tamanho(const FilaClientes *fila);

/* Libera UM cliente que já saiu da fila: primeiro os itens do carrinho
 * dele, depois o próprio nó. Aceita NULL (não faz nada). Sem retorno.
 * Custo O(k), onde k é o número de itens no carrinho do cliente. */
void cliente_liberar(Cliente *cliente);

/* Libera TODOS os clientes que ainda estão na fila (e os carrinhos deles)
 * e deixa a fila vazia, pronta para uso. A senha não volta a 1.
 * Parâmetro: fila. Sem retorno. Custo O(n + m) (clientes + itens). */
void fila_clientes_liberar(FilaClientes *fila);

#endif /* FILA_CLIENTES_H */
