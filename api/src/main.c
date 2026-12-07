/* main.c — composição MVC: inicia modelos, carrega CSV e abre transporte.
 * Uso: caixa-api [porta] [arquivo.csv]; sem argumentos usa PORTA ou 8080. */
#include <stdio.h>
#include <stdlib.h>
#include "controller/contexto.h"
#include "http/formulario.h"

/* Recebe configuração por argv/ambiente; roda API e salva/libera no encerramento. */
int main(int argc, char **argv)
{
    const char *texto_porta = argc > 1 ? argv[1] : getenv("PORTA");
    int porta = 8080;
    if (argc > 3 || (texto_porta != NULL && formulario_inteiro(texto_porta, &porta) != RES_OK) ||
        porta < 1 || porta > 65535) {
        fprintf(stderr, "uso: %s [porta de 1 a 65535] [arquivo.csv]\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *arquivo = argc > 2 ? argv[2] : "data/produtos.csv";
    Contexto contexto;
    contexto_iniciar(&contexto, arquivo);
    Resultado carga = persistencia_carregar(&contexto.estoque, arquivo);
    if (carga == RES_ERRO_ARQUIVO) fprintf(stderr, "aviso: não foi possível carregar %s; estoque vazio\n", arquivo);
    else if (carga != RES_OK) {
        fprintf(stderr, "%s\n", resultado_mensagem(carga));
        contexto_liberar(&contexto);
        return EXIT_FAILURE;
    }
    int resultado = servidor_rodar(&contexto, porta);
    if (resultado != 0) perror("servidor");
    /* Fora do handler de sinal: I/O e free são seguros neste ponto. */
    contexto_salvar(&contexto);
    contexto_liberar(&contexto);
    return resultado == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
