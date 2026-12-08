/* main.c — PONTO DE ENTRADA: monta o MVC e liga o servidor.
 *
 * Papel: é a "cola" do programa. Lê a configuração (porta e arquivo CSV),
 * cria o contexto, carrega o estoque, sobe o servidor e, ao encerrar,
 * salva e libera tudo. Não tem regra de negócio.
 *
 * Uso: caixa-api [porta] [arquivo.csv] [vendas.csv]
 *   sem argumentos: porta da variável PORTA ou 8080, e data/produtos.csv. */
#include <stdio.h>
#include <stdlib.h>
#include "controller/contexto.h"
#include "http/formulario.h"

/* Ponto de entrada do programa. Retorna EXIT_SUCCESS ou EXIT_FAILURE.
 * Fluxo: validar a porta → carregar o CSV → rodar o servidor → salvar →
 * liberar a memória. */
int main(int argc, char **argv)
{
    /* Porta: primeiro argumento; se não houver, a variável de ambiente PORTA;
     * se também não houver, "texto_porta" é NULL e usamos 8080. */
    const char *texto_porta = argc > 1 ? argv[1] : getenv("PORTA");
    int porta = 8080;
    /* Recusa mais de 3 argumentos, porta que não é número, ou porta fora de 1-65535. */
    if (argc > 4 || (texto_porta != NULL && formulario_inteiro(texto_porta, &porta) != RES_OK) ||
        porta < 1 || porta > 65535) {
        fprintf(stderr, "uso: %s [porta de 1 a 65535] [arquivo.csv] [vendas.csv]\n", argv[0]);
        return EXIT_FAILURE;
    }
    /* "arquivo" aponta para o texto do argumento ou para o caminho padrão (texto fixo). */
    const char *arquivo = argc > 2 ? argv[2] : "data/produtos.csv";
    Contexto contexto;
    contexto_iniciar(&contexto, arquivo);
    if (argc > 3) contexto.caminhos_ok = historico_iniciar(&contexto.historico, arquivo, argv[3]) == RES_OK;
    if (!contexto.caminhos_ok) { contexto_liberar(&contexto); return EXIT_FAILURE; }
    Resultado carga = persistencia_carregar(&contexto.estoque, arquivo);
    /* Arquivo que não existe não impede a API de subir: começa com estoque vazio.
     * No encerramento, contexto_salvar criará o arquivo. Outros erros param o programa. */
    if (carga == RES_ERRO_ARQUIVO) fprintf(stderr, "aviso: não foi possível carregar %s; estoque vazio\n", arquivo);
    else if (carga != RES_OK) {
        fprintf(stderr, "%s\n", resultado_mensagem(carga));
        contexto_liberar(&contexto); /* Libera o que já foi carregado antes de sair. */
        return EXIT_FAILURE;
    }
    carga = historico_carregar(&contexto.historico, &contexto.vendas, &contexto.movimentos);
    if (carga != RES_OK) {
        fprintf(stderr, "erro: não foi possível carregar todo o histórico\n");
        contexto_liberar(&contexto); /* Não atende com ids de um histórico parcialmente lido. */
        return EXIT_FAILURE;
    }
    /* Fica aqui até Ctrl+C ou SIGTERM. Só então chegamos às linhas abaixo. */
    int resultado = servidor_rodar(&contexto, porta);
    if (resultado != 0) perror("servidor"); /* perror mostra a mensagem do último erro do sistema. */
    /* Fora do handler de sinal: I/O e free são seguros neste ponto. */
    contexto_salvar(&contexto);
    contexto_liberar(&contexto);
    return resultado == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
