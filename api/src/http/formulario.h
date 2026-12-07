/* formulario.h — fronteira HTTP: campos de formulário e números validados. */
#ifndef FORMULARIO_H
#define FORMULARIO_H
#include <stddef.h>
#include "model/resultado.h"

/* Decodifica uma string URL; retorna INVALIDO para escape ruim, NUL ou excesso. */
Resultado formulario_decodificar(const char *origem, char *destino, size_t capacidade);
/* Copia um campo único; distingue ausente de inválido e não aceita duplicados. */
Resultado formulario_campo(const char *formulario, const char *nome, char *destino, size_t capacidade);
/* Converte inteiro decimal completo usando strtol; não altera saída em erro. */
Resultado formulario_inteiro(const char *texto, int *saida);
#endif
