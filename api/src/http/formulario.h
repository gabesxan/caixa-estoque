/* formulario.h — fronteira HTTP: campos de formulário e números validados. */
#ifndef FORMULARIO_H
#define FORMULARIO_H
#include <stddef.h>
#include "model/resultado.h"

/* Decodifica string URL ('+' -> espaço, %XY -> byte) de "origem" para "destino"
 * (buffer do chamador com "capacidade" bytes, incluindo '\0').
 * Retorno: RES_OK ou RES_INVALIDO (escape ruim, byte NUL ou excesso). */
Resultado formulario_decodificar(const char *origem, char *destino, size_t capacidade);

/* Procura o campo "nome" em "formulario" ("a=1&b=2") e copia o valor decodificado
 * para "destino" (buffer do chamador). Valida todos os pares e recusa duplicados.
 * Retorno: RES_OK, RES_NAO_ENCONTRADO (ausente) ou RES_INVALIDO. */
Resultado formulario_campo(const char *formulario, const char *nome, char *destino, size_t capacidade);

/* Converte texto decimal completo (dígitos e '-' opcional) em int usando strtol,
 * escrevendo em "*saida" (parâmetro de saída). Não altera "*saida" em erro.
 * Retorno: RES_OK ou RES_INVALIDO. */
Resultado formulario_inteiro(const char *texto, int *saida);
#endif
