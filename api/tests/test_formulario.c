/* test_formulario.c — casos válidos e malformados da entrada HTTP. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "http/formulario.h"

/* Confere uma condição uma vez; termina com linha e expressão se falhar. */
#define CONFERE(e) do { if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Exercita percent-encoding, limites, campos e inteiros; retorna status do teste. */
int main(void)
{
    char campo[32];
    CONFERE(formulario_decodificar("Caf%C3%A9+com+leite", campo, sizeof campo) == RES_OK);
    CONFERE(strcmp(campo, "Café com leite") == 0);
    CONFERE(formulario_decodificar("%2b%26%3D", campo, sizeof campo) == RES_OK);
    CONFERE(strcmp(campo, "+&=") == 0);
    CONFERE(formulario_decodificar("%", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_decodificar("%A", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_decodificar("%ZZ", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_decodificar("%00", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_decodificar("AB", campo, 2) == RES_INVALIDO);
    CONFERE(formulario_decodificar("AB", campo, 3) == RES_OK);
    CONFERE(formulario_campo("nome=Cafe&codigo=A1", "nome", campo, sizeof campo) == RES_OK);
    CONFERE(strcmp(campo, "Cafe") == 0);
    CONFERE(formulario_campo("no%6de=Cafe", "nome", campo, sizeof campo) == RES_OK);
    CONFERE(formulario_campo("nome=&x=1", "nome", campo, sizeof campo) == RES_OK && campo[0] == '\0');
    CONFERE(formulario_campo("nome=Cafe", "codigo", campo, sizeof campo) == RES_NAO_ENCONTRADO);
    CONFERE(formulario_campo("nome=a&nome=b", "nome", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_campo("nome=a&x=%00", "nome", campo, sizeof campo) == RES_INVALIDO);
    CONFERE(formulario_campo("nome", "nome", campo, sizeof campo) == RES_INVALIDO);
    int numero = 7;
    CONFERE(formulario_inteiro("2147483647", &numero) == RES_OK && numero == INT_MAX);
    CONFERE(formulario_inteiro("-2147483648", &numero) == RES_OK && numero == INT_MIN);
    CONFERE(formulario_inteiro("99999999999999999999", &numero) == RES_INVALIDO);
    CONFERE(formulario_inteiro("1x", &numero) == RES_INVALIDO);
    CONFERE(formulario_inteiro("", &numero) == RES_INVALIDO);
    CONFERE(formulario_inteiro(" 1", &numero) == RES_INVALIDO);
    CONFERE(formulario_inteiro("+1", &numero) == RES_INVALIDO);
    CONFERE(formulario_inteiro("-", &numero) == RES_INVALIDO);
    puts("Formulario: 26 verificacoes passaram.");
    return 0;
}
