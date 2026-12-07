/* formulario.c — decodificação limitada na fronteira HTTP, antes do model. */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "formulario.h"

/* Converte dígito hexadecimal recebido em valor; devolve -1 se inválido. */
static int hexadecimal(unsigned char letra)
{
    if (letra >= '0' && letra <= '9') return letra - '0';
    if (letra >= 'a' && letra <= 'f') return letra - 'a' + 10;
    if (letra >= 'A' && letra <= 'F') return letra - 'A' + 10;
    return -1;
}

/* Decodifica n bytes em destino limitado; devolve OK ou INVALIDO, nunca trunca. */
static Resultado decodificar_trecho(const char *origem, size_t n, char *destino, size_t capacidade)
{
    size_t escritos = 0;
    if (capacidade == 0) return RES_INVALIDO;
    for (size_t i = 0; i < n; ++i) {
        unsigned char letra = (unsigned char)origem[i];
        if (letra == '%') {
            if (i + 2 >= n) return RES_INVALIDO;
            int alto = hexadecimal((unsigned char)origem[i + 1]);
            int baixo = hexadecimal((unsigned char)origem[i + 2]);
            if (alto < 0 || baixo < 0) return RES_INVALIDO;
            letra = (unsigned char)(alto * 16 + baixo);
            i += 2;
        } else if (letra == '+') {
            letra = ' ';
        }
        if (letra == 0 || escritos + 1 >= capacidade) return RES_INVALIDO;
        if (destino != NULL) destino[escritos] = (char)letra;
        ++escritos;
    }
    if (destino != NULL) destino[escritos] = '\0';
    return RES_OK;
}

/* Decodifica string completa em buffer recebido; retorna resultado da validação. */
Resultado formulario_decodificar(const char *origem, char *destino, size_t capacidade)
{
    return decodificar_trecho(origem, strlen(origem), destino, capacidade);
}

/* Percorre pares nome=valor, validando também campos não procurados.
 * Retorna NÃO_ENCONTRADO, INVALIDO ou OK com o valor no destino recebido. */
Resultado formulario_campo(const char *formulario, const char *nome, char *destino, size_t capacidade)
{
    Resultado resultado = RES_NAO_ENCONTRADO;
    for (const char *inicio = formulario; *inicio != '\0';) {
        const char *fim = strchr(inicio, '&');
        if (fim == NULL) fim = inicio + strlen(inicio);
        const char *igual = memchr(inicio, '=', (size_t)(fim - inicio));
        if (igual == NULL || igual == inicio) return RES_INVALIDO;
        char chave[128];
        if (decodificar_trecho(inicio, (size_t)(igual - inicio), chave, sizeof chave) != RES_OK ||
            decodificar_trecho(igual + 1, (size_t)(fim - igual - 1), NULL, (size_t)(fim - igual)) != RES_OK) {
            return RES_INVALIDO;
        }
        if (strcmp(chave, nome) == 0) {
            if (resultado == RES_OK) return RES_INVALIDO;
            resultado = decodificar_trecho(igual + 1, (size_t)(fim - igual - 1), destino, capacidade);
            if (resultado != RES_OK) return resultado;
        }
        inicio = *fim == '&' ? fim + 1 : fim; /* Próximo par, sem estado global. */
    }
    return resultado;
}

/* Converte decimal sem espaços/+; usa strtol e valida faixa/fim antes da saída. */
Resultado formulario_inteiro(const char *texto, int *saida)
{
    const char *digito = texto;
    if (*digito == '-') ++digito;
    if (*digito == '\0') return RES_INVALIDO;
    for (; *digito != '\0'; ++digito) {
        if (*digito < '0' || *digito > '9') return RES_INVALIDO;
    }
    char *fim;
    errno = 0;
    long valor = strtol(texto, &fim, 10);
    if (errno == ERANGE || *fim != '\0' || valor < INT_MIN || valor > INT_MAX) return RES_INVALIDO;
    *saida = (int)valor;
    return RES_OK;
}
