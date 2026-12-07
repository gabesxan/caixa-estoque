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
/* Inicializa uma resposta vazia com status 200; sem retorno. */
void resposta_iniciar(Resposta *resposta);
/* Analisa bytes; retorna 0 (incompleta), 200, 400 ou 413. esperado recebe tamanho. */
int servidor_interpretar(const char *bytes, size_t tamanho, Requisicao *requisicao, size_t *esperado);
/* Atende em loopback até sinal; retorna 0 se encerrou normalmente, -1 em erro. */
int servidor_rodar(struct Contexto *contexto, int porta);
#endif
