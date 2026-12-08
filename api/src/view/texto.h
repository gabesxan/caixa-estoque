/*
 * texto.h — VIEW: buffer de texto dinâmico para montar respostas JSON.
 *
 * Estrutura de dados: VETOR DINÂMICO (um bloco de memória que cresce).
 *
 *   dados -> ['{' '"' 'a' '"' ':' '1' '}' '\0' . . . . . . . ]
 *             |<--- tamanho ---->|<-- espaço livre --------->|
 *             |<------------- capacidade ------------------->|
 *
 * "tamanho" é quantos caracteres já foram escritos (sem o '\0' final).
 * "capacidade" é quantos bytes o bloco tem. Quando o texto novo não cabe,
 * o bloco é aumentado com realloc. Quem chama não precisa se preocupar
 * com isso: basta anexar e, no fim, pegar o resultado com texto_conteudo.
 *
 * Use sempre o par texto_iniciar / texto_liberar para não vazar memória.
 */
#ifndef TEXTO_H
#define TEXTO_H

#include <stddef.h>

typedef struct {
    char *dados;        /* bloco de memória com o texto (terminado em '\0') */
    size_t tamanho;     /* quantos caracteres já foram escritos            */
    size_t capacidade;  /* quantos bytes o bloco tem alocados             */
    int erro;           /* 1 se alguma operação falhou por falta de memória */
} Texto;

/* Começa vazio (dados = NULL, tamanho = 0, capacidade = 0, erro = 0).
 * Não aloca memória ainda. Parâmetro: t (memória do chamador). Custo O(1). */
void texto_iniciar(Texto *t);

/* Anexa a string "s" no final, crescendo o bloco com realloc se precisar.
 * Posse: "t" é dono do buffer t->dados. Custo amortizado O(len(s)).
 * Retorno: 0 se deu certo, -1 se faltou memória (e marca t->erro = 1). */
int texto_anexar(Texto *t, const char *s);

/* Anexa usando um formato no estilo printf, por exemplo
 * texto_formatar(&t, "%d", 42). Cresce o buffer com realloc se precisar.
 * Retorno: 0 se deu certo, -1 em erro de formato ou memória (t->erro = 1). */
int texto_formatar(Texto *t, const char *formato, ...);

/* Anexa "s" entre aspas, já escapado para JSON: aspas, barra invertida,
 * quebra de linha, tab e outros caracteres de controle viram sequências
 * de escape. Bytes UTF-8 (acentos) passam iguais.
 * Retorno: 0 se deu certo, -1 se faltou memória (e marca t->erro = 1). */
int texto_anexar_json_string(Texto *t, const char *s);

/* Devolve ponteiro emprestado para o texto montado (ou literal "" se vazio).
 * Nunca devolve NULL; o ponteiro fica inválido após novo anexar ou liberar.
 * Custo O(1). */
const char *texto_conteudo(const Texto *t);

/* Libera o bloco t->dados com free e zera o buffer (pode ser reusado depois).
 * Parâmetro: t. Sem retorno. Custo O(1). */
void texto_liberar(Texto *t);

#endif /* TEXTO_H */
