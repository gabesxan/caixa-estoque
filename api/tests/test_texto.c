/*
 * test_texto.c — testes do buffer de texto dinâmico (view/texto.c).
 *
 * Não usa framework: cada teste é uma função com asserts simples.
 * Se um assert falhar, o programa para e mostra a linha exata.
 *
 * Como rodar (a partir da raiz do repositório):
 *   cc -std=c11 -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined \
 *      -D_POSIX_C_SOURCE=200809L -Iapi/src api/src/view/texto.c api/tests/test_texto.c \
 *      -o /tmp/test_texto && /tmp/test_texto
 */
#include "view/texto.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Confere se o conteúdo do buffer é exatamente "esperado". */
static void verificar(const Texto *t, const char *esperado) {
    assert(strcmp(texto_conteudo(t), esperado) == 0);
    assert(t->tamanho == strlen(esperado));
}

/* Começa vazio: sem memória alocada e conteúdo "" (nunca NULL). */
static void teste_iniciar_vazio(void) {
    Texto t;
    texto_iniciar(&t);

    assert(t.dados == NULL);
    assert(t.tamanho == 0);
    assert(t.capacidade == 0);
    assert(t.erro == 0);
    assert(strcmp(texto_conteudo(&t), "") == 0);

    texto_liberar(&t);
}

/* Anexar além da capacidade inicial faz o buffer crescer sem perder dados. */
static void teste_crescimento(void) {
    Texto t;
    texto_iniciar(&t);

    /* 100 caracteres: bem acima da capacidade inicial de 16. */
    char esperado[101];
    for (int i = 0; i < 100; i++) {
        esperado[i] = (char)('a' + (i % 26));
    }
    esperado[100] = '\0';

    for (int i = 0; i < 100; i++) {
        char um[2] = { esperado[i], '\0' };
        assert(texto_anexar(&t, um) == 0);
    }

    verificar(&t, esperado);
    assert(t.capacidade >= 101);   /* cresceu o suficiente */
    assert(t.erro == 0);

    texto_liberar(&t);
}

/* Anexa "n" letras 'x' (usado só para encher o buffer nos testes). */
static int anexar_xs(Texto *t, size_t n) {
    char tmp[65];
    memset(tmp, 'x', n);
    tmp[n] = '\0';
    return texto_anexar(t, tmp);
}

/* A capacidade dobra: 16 -> 32 -> 64 (começa em 16, contando o '\0'). */
static void teste_capacidade_dobra(void) {
    Texto t;
    texto_iniciar(&t);

    /* 16 caracteres + '\0' = 17 bytes: passa de 16, então dobra para 32. */
    assert(anexar_xs(&t, 16) == 0);
    assert(t.capacidade == 32);

    /* Até 31 caracteres + '\0' cabe sem crescer. */
    assert(anexar_xs(&t, 15) == 0);
    assert(t.capacidade == 32);

    /* 32 caracteres + '\0' = 33 bytes: dobra para 64. */
    assert(anexar_xs(&t, 1) == 0);
    assert(t.capacidade == 64);

    texto_liberar(&t);
}

/* texto_formatar usa formato estilo printf, inclusive números. */
static void teste_formatar(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_formatar(&t, "{\"id\": %d, ", 42) == 0);
    assert(texto_formatar(&t, "\"total\": %d.%02d}", 4, 99) == 0);
    verificar(&t, "{\"id\": 42, \"total\": 4.99}");

    texto_liberar(&t);
}

/* Formatar algo maior que a capacidade também precisa funcionar. */
static void teste_formatar_grande(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_formatar(&t, "%s", "abcdefghijklmnopqrstuvwxyz0123456789") == 0);
    verificar(&t, "abcdefghijklmnopqrstuvwxyz0123456789");

    texto_liberar(&t);
}

/* Aspas, barra invertida, quebra de linha e tab são escapados. */
static void teste_escape_json(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_anexar_json_string(&t, "diz \"oi\"\\\n\tfim\r") == 0);
    verificar(&t, "\"diz \\\"oi\\\"\\\\\\n\\tfim\\r\"");

    texto_liberar(&t);
}

/* Outros caracteres de controle (menores que 0x20) viram \u00XX. */
static void teste_escape_controle(void) {
    Texto t;
    texto_iniciar(&t);

    char s[3] = { '\x01', 'A', '\0' };
    assert(texto_anexar_json_string(&t, s) == 0);
    verificar(&t, "\"\\u0001A\"");

    texto_liberar(&t);
}

/* Acentos UTF-8 passam exatamente como estão (não viram \u...). */
static void teste_acentos_intactos(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_anexar_json_string(&t, "Água mineral — pão de queijo") == 0);
    verificar(&t, "\"Água mineral — pão de queijo\"");

    texto_liberar(&t);
}

/* Um JSON montado com várias partes sai correto e com aspas no lugar. */
static void teste_montagem_json(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_anexar(&t, "{\"nome\": ") == 0);
    assert(texto_anexar_json_string(&t, "Café \"especial\"") == 0);
    assert(texto_anexar(&t, ", \"preco_centavos\": ") == 0);
    assert(texto_formatar(&t, "%d}", 1250) == 0);
    verificar(&t, "{\"nome\": \"Café \\\"especial\\\"\", \"preco_centavos\": 1250}");

    texto_liberar(&t);
}

/* Liberar e reusar: depois de liberar, o mesmo Texto volta a funcionar. */
static void teste_liberar_e_reusar(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_anexar(&t, "primeiro uso com texto suficiente para alocar") == 0);
    texto_liberar(&t);

    assert(t.dados == NULL);
    assert(t.tamanho == 0);
    assert(t.capacidade == 0);
    assert(strcmp(texto_conteudo(&t), "") == 0);

    assert(texto_anexar(&t, "segundo uso") == 0);
    verificar(&t, "segundo uso");

    texto_liberar(&t);
}

/* NULL passado como texto é tratado como vazio, sem quebrar. */
static void teste_null_e_vazio(void) {
    Texto t;
    texto_iniciar(&t);

    assert(texto_anexar(&t, NULL) == 0);
    assert(texto_anexar_json_string(&t, NULL) == 0);
    assert(strcmp(texto_conteudo(&t), "\"\"") == 0);

    texto_liberar(&t);
}

int main(void) {
    teste_iniciar_vazio();
    teste_crescimento();
    teste_capacidade_dobra();
    teste_formatar();
    teste_formatar_grande();
    teste_escape_json();
    teste_escape_controle();
    teste_acentos_intactos();
    teste_montagem_json();
    teste_liberar_e_reusar();
    teste_null_e_vazio();

    printf("test_texto: todos os testes passaram\n");
    return 0;
}
