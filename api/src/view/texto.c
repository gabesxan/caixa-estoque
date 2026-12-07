/*
 * texto.c — VIEW: implementação do buffer de texto dinâmico.
 *
 * Ideia central (para explicar a um estudante):
 *   Não dá para saber de antemão quanto texto um JSON vai ter. Então o
 *   buffer começa pequeno e cresce quando precisa. Cada crescimento usa
 *   realloc, que pode copiar o bloco inteiro para outro lugar da memória.
 *
 * Por que DOBRAR a capacidade e não aumentar 1 byte de cada vez?
 *   Se crescêssemos de 1 em 1, anexar N caracteres custaria copiar
 *   1 + 2 + 3 + ... + N bytes: um total de N² / 2, muito caro.
 *   Dobrando, os tamanhos seguem 16, 32, 64, 128... Só ~log2(N) cópias
 *   acontecem, e a soma de todas as cópias fica menor que 2N. Assim,
 *   cada caractere "paga" em média uma cópia constante: é o chamado
 *   custo AMORTIZADO O(1) por caractere anexado.
 */
#include "texto.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Tamanho inicial do bloco na primeira vez que ele precisa de memória. */
#define CAPACIDADE_INICIAL 16

/* Garante que o bloco caiba "necessario" bytes (contando o '\0' final).
 * Só aumenta a capacidade quando preciso, dobrando até caber.
 * Devolve 0 se deu certo, -1 se faltou memória. Em caso de falha, o
 * bloco antigo continua valendo: nenhum texto é perdido. */
static int texto_garantir_capacidade(Texto *t, size_t necessario) {
    if (necessario <= t->capacidade) {
        return 0; /* já cabe, nada a fazer */
    }

    size_t nova = t->capacidade ? t->capacidade : CAPACIDADE_INICIAL;

    /* Dobra até caber. O limite evita estourar size_t em uma conta
     * gigante (um número que passa de SIZE_MAX / 2 não dobra mais). */
    while (nova < necessario) {
        if (nova > SIZE_MAX / 2) {
            t->erro = 1;
            return -1;
        }
        nova *= 2;
    }

    /* realloc(NULL, n) equivale a malloc(n), então serve para a 1ª vez. */
    char *novo_bloco = realloc(t->dados, nova);
    if (novo_bloco == NULL) {
        t->erro = 1;   /* o bloco antigo ainda é válido: não o perdemos */
        return -1;
    }

    t->dados = novo_bloco;
    t->capacidade = nova;
    return 0;
}

/* Copia "n" bytes de "trecho" para o final do buffer e fecha com '\0'.
 * É a única função que realmente escreve dados; as outras chamam esta. */
static int texto_anexar_bytes(Texto *t, const char *trecho, size_t n) {
    if (texto_garantir_capacidade(t, t->tamanho + n + 1) != 0) {
        return -1;
    }

    if (n > 0) {
        memcpy(t->dados + t->tamanho, trecho, n);
    }
    t->tamanho += n;
    t->dados[t->tamanho] = '\0';   /* o texto sempre termina com '\0' */
    return 0;
}

void texto_iniciar(Texto *t) {
    t->dados = NULL;
    t->tamanho = 0;
    t->capacidade = 0;
    t->erro = 0;
}

int texto_anexar(Texto *t, const char *s) {
    if (s == NULL) {
        s = "";   /* NULL é tratado como texto vazio */
    }
    return texto_anexar_bytes(t, s, strlen(s));
}

int texto_formatar(Texto *t, const char *formato, ...) {
    va_list args;
    va_list copia;

    /* Precisamos ler os argumentos DUAS vezes: uma para medir e outra
     * para escrever. va_copy cria uma cópia da lista de argumentos. */
    va_start(args, formato);
    va_copy(copia, args);

    /* 1ª passada: vsnprintf com NULL só conta quantos caracteres sairiam. */
    int tamanho_formatado = vsnprintf(NULL, 0, formato, args);
    va_end(args);

    if (tamanho_formatado < 0) {
        va_end(copia);
        return -1;   /* erro de formato */
    }

    /* Garante espaço para o texto formatado e para o '\0'. */
    if (texto_garantir_capacidade(t, t->tamanho + (size_t)tamanho_formatado + 1) != 0) {
        va_end(copia);
        return -1;
    }

    /* 2ª passada: escreve direto no fim do buffer. vsnprintf acrescenta
     * o '\0' sozinho, e o espaço já foi reservado acima. */
    vsnprintf(t->dados + t->tamanho, (size_t)tamanho_formatado + 1, formato, copia);
    va_end(copia);

    t->tamanho += (size_t)tamanho_formatado;
    return 0;
}

int texto_anexar_json_string(Texto *t, const char *s) {
    if (s == NULL) {
        s = "";
    }

    if (texto_anexar_bytes(t, "\"", 1) != 0) {
        return -1;
    }

    /* Percorre byte a byte. unsigned char evita que bytes UTF-8 (acentos,
     * que têm bit alto ligado) sejam tratados como valores negativos. */
    for (const unsigned char *p = (const unsigned char *)s; *p != '\0'; p++) {
        char escapado[8];
        const char *saida = NULL;
        size_t n = 1;

        switch (*p) {
            case '"':  saida = "\\\""; n = 2; break;
            case '\\': saida = "\\\\"; n = 2; break;
            case '\n': saida = "\\n";  n = 2; break;
            case '\r': saida = "\\r";  n = 2; break;
            case '\t': saida = "\\t";  n = 2; break;
            default:
                if (*p < 0x20) {
                    /* Outros caracteres de controle viram \u00XX. */
                    snprintf(escapado, sizeof escapado, "\\u%04x", (unsigned)*p);
                    saida = escapado;
                    n = 6;
                } else {
                    /* Caractere normal (inclui bytes UTF-8): passa igual. */
                    saida = (const char *)p;
                    n = 1;
                }
                break;
        }

        if (texto_anexar_bytes(t, saida, n) != 0) {
            return -1;
        }
    }

    return texto_anexar_bytes(t, "\"", 1);
}

const char *texto_conteudo(const Texto *t) {
    /* Antes de qualquer anexo, dados é NULL: devolvemos "" no lugar. */
    return t->dados != NULL ? t->dados : "";
}

void texto_liberar(Texto *t) {
    free(t->dados);   /* free(NULL) não faz nada, então é seguro */
    texto_iniciar(t); /* zera tudo para o buffer poder ser reusado */
}
