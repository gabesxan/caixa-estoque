/* test_historico.c — ida e volta, arquivo ausente, linha ruim e append sem duplicar. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "model/historico.h"

/* Avalia uma condição e mostra a linha se falhar; não depende de NDEBUG. */
#define CONFERE(e) do { if (!(e)) { fprintf(stderr,"linha %d: %s\n",__LINE__,#e); exit(1); } } while (0)

/* Cria duas vendas e 65 eventos, grava e recupera; devolve status ao sistema. */
int main(void)
{
    char arquivo[] = "/tmp/bip-historico-XXXXXX";
    int fd = mkstemp(arquivo);
    CONFERE(fd >= 0);
    close(fd);
    Historico historico;
    CONFERE(historico_iniciar(&historico, arquivo, arquivo) == RES_INVALIDO);
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    PilhaVendas vendas;
    FilaMovimentos fila;
    pilha_iniciar(&vendas);
    fila_iniciar(&fila);
    CONFERE(historico_carregar(&historico, &vendas, &fila) == RES_OK);
    CONFERE(vendas.tamanho == 0 && fila.quantidade == 0);
    Carrinho carrinho;
    carrinho_iniciar(&carrinho);
    Produto *produto = produto_criar("A1", "Cafe", 250, 10, 2);
    CONFERE(produto != NULL);
    CONFERE(carrinho_adicionar(&carrinho, produto, 2) == RES_OK);
    Venda *primeira = venda_criar(4, &carrinho, PAGAMENTO_DINHEIRO, 1000);
    Venda *segunda = venda_criar(8, &carrinho, PAGAMENTO_PIX, 0);
    CONFERE(primeira != NULL && segunda != NULL);
    pilha_empilhar(&vendas, primeira);
    pilha_empilhar(&vendas, segunda);
    CONFERE(historico_salvar_vendas(&historico, &vendas) == RES_OK);
    CONFERE(historico_salvar_vendas(&historico, &vendas) == RES_OK);
    /* Simula append confirmado no disco, mas não no cursor: ids não devem duplicar. */
    historico.ultima_venda_gravada = 0;
    CONFERE(historico_salvar_vendas(&historico, &vendas) == RES_OK);
    CONFERE(historico_reservar(&historico, 65) == RES_OK);
    for (int i = 0; i < 65; ++i) {
        TipoMovimento tipo = i == 64 ? MOV_PAGAMENTO_DESISTIDO : i == 63 ? MOV_PAGAMENTO_RECUSADO : MOV_ENTRADA;
        Movimento movimento = movimento_criar(tipo, NULL, i, 12345 + i);
        strcpy(movimento.codigo, "A1");
        strcpy(movimento.nome, "Cafe");
        historico_registrar(&historico, &movimento);
    }
    CONFERE(historico_salvar_movimentos(&historico) == RES_OK && historico.quantidade == 0);
    CONFERE(historico_salvar_movimentos(&historico) == RES_OK);
    FILE *ruim = fopen(historico.arquivo_vendas, "a");
    CONFERE(ruim != NULL);
    fputs("invalida\nV;9;123;pix;500;500;0;1\nI;A1;Cafe;250;2\n", ruim); /* Sem F: incompleta. */
    fclose(ruim);
    ruim = fopen(historico.arquivo_movimentos, "a");
    CONFERE(ruim != NULL);
    fputs("invalida\nM;999;99;123;1;A1;Cafe\nM;123;0;", ruim); /* Cauda sem newline. */
    fclose(ruim);
    pilha_liberar(&vendas);
    historico_liberar(&historico);
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    CONFERE(historico_carregar(&historico, &vendas, &fila) == RES_OK);
    CONFERE(vendas.tamanho == 2 && vendas.topo->id == 8 && vendas.topo->abaixo->id == 4);
    CONFERE(vendas.proximo_id == 9 && vendas.topo->itens[0].quantidade == 2);
    CONFERE(vendas.topo->abaixo->troco_centavos == 500);
    CONFERE(fila_obter_recente(&fila, 0)->tipo == MOV_PAGAMENTO_DESISTIDO);
    CONFERE(fila_obter_recente(&fila, 1)->tipo == MOV_PAGAMENTO_RECUSADO);
    CONFERE(fila.quantidade == 50 && fila_obter_recente(&fila, 0)->quantidade == 64);
    CONFERE(fila_obter_recente(&fila, 49)->data == 12360 && historico.proximo_evento == 66);
    /* Uma venda completa após um bloco incompleto precisa continuar recuperável. */
    Venda *terceira = venda_criar(9, &carrinho, PAGAMENTO_CARTAO, 0);
    CONFERE(terceira != NULL);
    pilha_empilhar(&vendas, terceira);
    CONFERE(historico_salvar_vendas(&historico, &vendas) == RES_OK);
    pilha_liberar(&vendas);
    fila_iniciar(&fila);
    historico_liberar(&historico);
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    CONFERE(historico_carregar(&historico, &vendas, &fila) == RES_OK);
    CONFERE(vendas.tamanho == 3 && vendas.topo->id == 9 && vendas.proximo_id == 10);
    carrinho_esvaziar(&carrinho);
    free(produto);
    pilha_liberar(&vendas);
    unlink(historico.arquivo_vendas);
    unlink(historico.arquivo_movimentos);
    unlink(arquivo);
    historico_liberar(&historico);
    puts("Historico: vendas, ordem, ids, movimentos e linhas invalidas passaram.");
    return 0;
}
