/* test_contexto_historico.c — falha de disco conserva eventos além da visão de 50. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "controller/contexto.h"

/* Confere condição sem depender de NDEBUG; encerra mostrando a linha em falha. */
#define CONFERE(e) do { if (!(e)) { fprintf(stderr,"linha %d: %s\n",__LINE__,#e); exit(1); } } while (0)

/* Simula caminhos indisponíveis e recuperação; retorna sucesso ao sistema. */
int main(void)
{
    char arquivo[] = "/tmp/bip-pendencias-XXXXXX";
    int fd = mkstemp(arquivo);
    CONFERE(fd >= 0);
    close(fd);
    Contexto contexto;
    contexto_iniciar(&contexto, arquivo);
    Historico caminhos = contexto.historico; /* Só os nomes: ainda não há vetor alocado. */
    contexto.arquivo_csv = "/bip-diretorio-inexistente/estoque.csv";
    strcpy(contexto.historico.arquivo_vendas, "/bip-diretorio-inexistente/vendas.csv");
    strcpy(contexto.historico.arquivo_movimentos, "/bip-diretorio-inexistente/movimentos.csv");
    CONFERE(contexto_reservar_eventos(&contexto, 65) == RES_OK);
    for (int i = 0; i < 65; ++i) contexto_registrar(&contexto, MOV_CANCELAMENTO, NULL, i);
    contexto_salvar(&contexto);
    CONFERE(!contexto.gravacao_ok && contexto.historico.quantidade == 65);
    CONFERE(contexto.movimentos.quantidade == 50);
    contexto.arquivo_csv = arquivo;
    strcpy(contexto.historico.arquivo_vendas, caminhos.arquivo_vendas);
    strcpy(contexto.historico.arquivo_movimentos, caminhos.arquivo_movimentos);
    contexto_salvar(&contexto);
    CONFERE(contexto.gravacao_ok && contexto.historico.quantidade == 0);
    contexto_liberar(&contexto);
    contexto_iniciar(&contexto, arquivo);
    CONFERE(historico_carregar(&contexto.historico, &contexto.vendas, &contexto.movimentos) == RES_OK);
    CONFERE(contexto.movimentos.quantidade == 50 && contexto.historico.proximo_evento == 66);
    CONFERE(fila_obter_recente(&contexto.movimentos, 0)->quantidade == 64);
    CONFERE(fila_obter_recente(&contexto.movimentos, 49)->quantidade == 15);
    unlink(contexto.historico.arquivo_movimentos);
    unlink(arquivo);
    contexto_liberar(&contexto);
    puts("Pendencias: falha e recuperacao de 65 eventos passaram.");
    return 0;
}
