/* servidor.h — transporte HTTP limitado; não conhece regras de venda. */
#ifndef SERVIDOR_H
#define SERVIDOR_H
#include <stddef.h>
#include "view/texto.h"

#define LIMITE_CABECALHOS 8192
#define LIMITE_CORPO 8192
#define LIMITE_CAMINHO 1024

typedef struct {
    char metodo[16];
    char caminho[LIMITE_CAMINHO];
    char query[LIMITE_CABECALHOS + 1];
    char corpo[LIMITE_CORPO + 1];
} Requisicao;

typedef struct {
    int status;
    Texto corpo; /* A resposta possui este buffer e o libera após enviar. */
} Resposta;

struct Contexto;
/* Inicializa uma resposta vazia com status 200 e corpo vazio.
 * Parâmetro: resposta (memória do chamador). Sem retorno. */
void resposta_iniciar(Resposta *resposta);

/* Analisa "tamanho" bytes recebidos do socket e preenche "*requisicao" quando
 * completa. "*esperado" (saída) recebe o tamanho total esperado do pedido.
 * Retorno: 0 (faltam bytes), 200 (completa), 400 (mal formada) ou 413 (grande demais). */
int servidor_interpretar(const char *bytes, size_t tamanho, Requisicao *requisicao, size_t *esperado);

/* Sobe o servidor HTTP em 127.0.0.1 na "porta" e atende uma requisição por vez
 * até receber SIGINT/SIGTERM. Não libera "contexto" (posse de main).
 * Retorno: 0 se encerrou normalmente, -1 em erro de socket/bind/listen/poll. */
int servidor_rodar(struct Contexto *contexto, int porta);
#endif
