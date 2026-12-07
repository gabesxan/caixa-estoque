/* formulario.c — CAMADA HTTP: lê e decodifica "chave=valor&chave=valor".
 *
 * Papel no MVC: é a fronteira entre o texto que chegou pela rede e os tipos
 * do programa. Tudo que vem do cliente (corpo do formulário ou a query da URL)
 * passa aqui antes de chegar ao controller ou ao model. Não conhece produtos.
 *
 * Regra de ouro: texto vindo de fora nunca é confiável. Por isso cada função
 * confere limites e devolve Resultado em vez de escrever sem checar. */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "formulario.h"

/* Converte um caractere hexadecimal ('0'-'9', 'a'-'f', 'A'-'F') no valor 0-15.
 * Retorno: o valor, ou -1 se o caractere não for hexadecimal.
 * Usada para decodificar "%20": o '2' vale 2 e o '0' vale 0, então 2*16+0 = 32 (espaço). */
static int hexadecimal(unsigned char letra)
{
    if (letra >= '0' && letra <= '9') return letra - '0';
    if (letra >= 'a' && letra <= 'f') return letra - 'a' + 10;
    if (letra >= 'A' && letra <= 'F') return letra - 'A' + 10;
    return -1;
}

/* Decodifica "n" bytes de "origem" para "destino" (formato de URL).
 *   '+'      vira espaço;
 *   '%XY'    vira o byte de valor hexadecimal XY;
 *   o resto  é copiado como está.
 *
 * "destino" pode ser NULL: nesse caso a função só CONFERE se o trecho é válido
 * e cabe em "capacidade", sem escrever nada (útil para validar antes).
 * Retorno: RES_OK, ou RES_INVALIDO se houver '%' incompleto, hexadecimal
 * inválido, byte 0 (que terminaria o texto cedo) ou falta de espaço. */
static Resultado decodificar_trecho(const char *origem, size_t n, char *destino, size_t capacidade)
{
    size_t escritos = 0;
    if (capacidade == 0) return RES_INVALIDO;
    for (size_t i = 0; i < n; ++i) {
        unsigned char letra = (unsigned char)origem[i];
        if (letra == '%') {
            /* Precisa de dois caracteres depois do '%'. "i + 2 >= n" confere isso antes de lê-los. */
            if (i + 2 >= n) return RES_INVALIDO;
            int alto = hexadecimal((unsigned char)origem[i + 1]);
            int baixo = hexadecimal((unsigned char)origem[i + 2]);
            if (alto < 0 || baixo < 0) return RES_INVALIDO;
            letra = (unsigned char)(alto * 16 + baixo);
            i += 2; /* Já lemos os dois dígitos: pula-os. */
        } else if (letra == '+') {
            letra = ' ';
        }
        /* "escritos + 1 >= capacidade" reserva 1 byte para o '\0' final. */
        if (letra == 0 || escritos + 1 >= capacidade) return RES_INVALIDO;
        if (destino != NULL) destino[escritos] = (char)letra;
        ++escritos;
    }
    if (destino != NULL) destino[escritos] = '\0';
    return RES_OK;
}

/* Decodifica uma string terminada em '\0' inteira, por exemplo o código que
 * veio na URL. Devolve RES_OK ou RES_INVALIDO, como decodificar_trecho. */
Resultado formulario_decodificar(const char *origem, char *destino, size_t capacidade)
{
    return decodificar_trecho(origem, strlen(origem), destino, capacidade);
}

/* Procura o campo "nome" dentro de "formulario" (texto no formato
 * "a=1&b=2") e copia o valor decodificado para "destino".
 *
 * Retorno:
 *   RES_OK            → achou o campo (valor em "destino");
 *   RES_NAO_ENCONTRADO → o campo não existe (não é erro, pode ser opcional);
 *   RES_INVALIDO      → formato ruim, ou o campo aparece duas vezes.
 *
 * Percorremos os pares com um ponteiro "inicio" que avança de '&' em '&'.
 * Todos os pares são validados, mesmo os que não procuramos. */
Resultado formulario_campo(const char *formulario, const char *nome, char *destino, size_t capacidade)
{
    Resultado resultado = RES_NAO_ENCONTRADO;
    for (const char *inicio = formulario; *inicio != '\0';) {
        const char *fim = strchr(inicio, '&'); /* Onde este par termina. */
        if (fim == NULL) fim = inicio + strlen(inicio); /* Último par: termina no '\0'. */
        const char *igual = memchr(inicio, '=', (size_t)(fim - inicio)); /* Primeiro '=' do par. */
        if (igual == NULL || igual == inicio) return RES_INVALIDO; /* Sem '=' ou sem chave. */
        char chave[128];
        /* Decodifica a chave (até o '=') e confere o valor (depois do '=').
         * O valor é validado com destino NULL, só para ver se é válido. */
        if (decodificar_trecho(inicio, (size_t)(igual - inicio), chave, sizeof chave) != RES_OK ||
            decodificar_trecho(igual + 1, (size_t)(fim - igual - 1), NULL, (size_t)(fim - igual)) != RES_OK) {
            return RES_INVALIDO;
        }
        if (strcmp(chave, nome) == 0) {
            if (resultado == RES_OK) return RES_INVALIDO; /* Campo repetido: pedido ambíguo. */
            resultado = decodificar_trecho(igual + 1, (size_t)(fim - igual - 1), destino, capacidade);
            if (resultado != RES_OK) return resultado;
        }
        /* Próximo par: se parou num '&', pula o '&'; se parou no '\0', o laço acaba. */
        inicio = *fim == '&' ? fim + 1 : fim; /* Próximo par, sem estado global. */
    }
    return resultado;
}

/* Converte texto decimal (ex.: "-12") em int, com checagem completa.
 * Aceita só dígitos com um '-' opcional no começo: nada de espaços, '+' ou
 * letras. Retorno: RES_OK (valor em "saida") ou RES_INVALIDO. */
Resultado formulario_inteiro(const char *texto, int *saida)
{
    const char *digito = texto;
    if (*digito == '-') ++digito; /* Pula o sinal para conferir só os dígitos. */
    if (*digito == '\0') return RES_INVALIDO; /* "-" sozinho ou texto vazio. */
    for (; *digito != '\0'; ++digito) {
        if (*digito < '0' || *digito > '9') return RES_INVALIDO;
    }
    char *fim;
    errno = 0; /* strtol sinaliza estouro por errno; zeramos antes de chamar. */
    long valor = strtol(texto, &fim, 10);
    /* Estouro de long (ERANGE), sobra de caracteres (*fim) ou fora de int → inválido. */
    if (errno == ERANGE || *fim != '\0' || valor < INT_MIN || valor > INT_MAX) return RES_INVALIDO;
    *saida = (int)valor;
    return RES_OK;
}
