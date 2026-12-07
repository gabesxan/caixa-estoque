/* alocacao_controlada.h — injeção de falha somente no binário test_memoria.
 * Inclui stdlib antes da macro para preservar os protótipos da biblioteca.
 * O código de produção continua chamando malloc sem depender dos testes. */
#ifndef ALOCACAO_CONTROLADA_H
#define ALOCACAO_CONTROLADA_H

#include <stdlib.h>

/* Recebe tamanho em bytes; devolve memória ou NULL conforme o cenário. */
void *alocacao_teste(size_t tamanho);
#define malloc alocacao_teste

#endif /* ALOCACAO_CONTROLADA_H */
