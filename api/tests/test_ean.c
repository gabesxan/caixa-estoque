/* test_ean.c — testes do dígito verificador de EAN-8/EAN-13 e da regra
 * "código interno" (ver produto.h). Sem biblioteca: asserts com CONFERE. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/produto.h"

static int verificacoes;

/* CONFERE avalia a expressão uma vez; em falha mostra arquivo e linha. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* EAN-13 real (Coca-Cola 2 L): DV 7 confere; trocar o último dígito quebra. */
static void testar_ean13(void)
{
    CONFERE(ean_digito_verificador("789490001151", 12) == 7);
    CONFERE(codigo_conferir_ean("7894900011517") == RES_OK);
    CONFERE(codigo_conferir_ean("7894900011518") == RES_EAN_INVALIDO);
    CONFERE(codigo_conferir_ean("7894900011510") == RES_EAN_INVALIDO);
}

/* EAN-8 de exemplo clássico 9638507-4: DV 4 confere. */
static void testar_ean8(void)
{
    CONFERE(ean_digito_verificador("9638507", 7) == 4);
    CONFERE(codigo_conferir_ean("96385074") == RES_OK);
    CONFERE(codigo_conferir_ean("96385075") == RES_EAN_INVALIDO);
}

/* Zeros à esquerda fazem parte do código (a string é preservada). Feijão
 * Camil com DV certo, começando com "000". */
static void testar_zeros_a_esquerda(void)
{
    CONFERE(codigo_conferir_ean("0004932000060") == RES_OK);
    CONFERE(codigo_conferir_ean("0004932000061") == RES_EAN_INVALIDO);
}

/* Código interno (letras, tamanhos fora de 8/13) passa sem checar DV. */
static void testar_codigo_interno(void)
{
    CONFERE(codigo_conferir_ean("QA1") == RES_OK);
    CONFERE(codigo_conferir_ean("A1") == RES_OK);
    CONFERE(codigo_conferir_ean("7894900A") == RES_OK);       /* 8 caracteres com letra */
    CONFERE(codigo_conferir_ean("1234567") == RES_OK);        /* 7 dígitos: não é EAN */
    /* Escolha documentada: 12 e 14 dígitos NÃO são EAN; viram código interno. */
    CONFERE(codigo_conferir_ean("789490001151") == RES_OK);
    CONFERE(codigo_conferir_ean("78949000115170") == RES_OK);
}

/* produto_validar usa a mesma regra: DV errado vira RES_EAN_INVALIDO. */
static void testar_produto_validar(void)
{
    CONFERE(produto_validar("7894900011517", "Coca", 899, 5, 1) == RES_OK);
    CONFERE(produto_validar("7894900011518", "Coca", 899, 5, 1) == RES_EAN_INVALIDO);
    CONFERE(produto_validar("A1", "Cafe", 250, 5, 1) == RES_OK);
}

int main(void)
{
    testar_ean13();
    testar_ean8();
    testar_zeros_a_esquerda();
    testar_codigo_interno();
    testar_produto_validar();
    printf("EAN: %d verificações passaram\n", verificacoes);
    return 0;
}
