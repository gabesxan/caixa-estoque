/* test_inventario.c — inventário (E1), motivo e observação (E2) e log de movimentos.
 *
 * Cobre no MODEL, sem HTTP:
 *   - parse de "codigo:contagem,..." (formato, limites, repetido, inexistente);
 *   - "validar tudo, depois aplicar": em qualquer falha nenhum produto muda;
 *   - diferença com sinal (contagem - saldo anterior);
 *   - motivos permitidos na saída e no inventário, regra da observação;
 *   - log em disco com motivo/observação/saldos e leitura de linhas antigas. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "model/inventario.h"
#include "model/historico.h"

static int verificacoes;
/* Avalia uma vez e mostra linha/expressão em falha; não depende de NDEBUG. */
#define CONFERE(e) do { ++verificacoes; if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Monta um estoque com três produtos (A1=10, B2=5, C3=0); sem retorno. */
static void montar_estoque(Estoque *estoque)
{
    estoque_iniciar(estoque);
    CONFERE(estoque_inserir(estoque, produto_criar("A1", "Cafe", 250, 10, 2)) == RES_OK);
    CONFERE(estoque_inserir(estoque, produto_criar("B2", "Pao", 100, 5, 1)) == RES_OK);
    CONFERE(estoque_inserir(estoque, produto_criar("C3", "Sal", 300, 0, 0)) == RES_OK);
}

/* 1 se as quantidades continuam as originais (10, 5, 0). */
static int intacto(Estoque *estoque)
{
    return estoque_buscar(estoque, "A1")->quantidade == 10 &&
           estoque_buscar(estoque, "B2")->quantidade == 5 &&
           estoque_buscar(estoque, "C3")->quantidade == 0;
}

/* Entradas recusadas: nenhuma muda o estoque e nenhuma deixa memória presa. */
static void testar_falhas_nao_mudam_nada(void)
{
    Estoque estoque;
    montar_estoque(&estoque);
    Inventario inventario;
    const char *invalidos[] = {
        "",                 /* vazio */
        "A1",               /* sem ':' */
        "A1:",              /* contagem vazia */
        ":3",               /* código vazio */
        "A1:3,",            /* item vazio no fim */
        ",A1:3",            /* item vazio no início */
        "A1:3,,B2:1",       /* item vazio no meio */
        "A1:-1",            /* negativo */
        "A1:+3",            /* sinal não é dígito */
        "A1:3x",            /* lixo depois do número */
        "A1:1:2",           /* dois ':' */
        "A1:100001",        /* acima de QUANTIDADE_MAXIMA */
        "A1:99999999999999999999", /* estoura long */
        "A1:3,A1:4",        /* código repetido */
        "B2:1,A1:3,B2:2",   /* repetido não adjacente */
        "A1234567890123456789012345678901234:1" /* código longo demais */
    };
    for (size_t i = 0; i < sizeof invalidos / sizeof invalidos[0]; ++i) {
        CONFERE(inventario_preparar(&inventario, &estoque, invalidos[i]) == RES_INVALIDO);
        CONFERE(inventario.itens == NULL && inventario.quantidade == 0);
        CONFERE(intacto(&estoque));
    }
    /* Inexistente é 404, mesmo depois de itens válidos: nada muda. */
    CONFERE(inventario_preparar(&inventario, &estoque, "A1:30,ZZ:1") == RES_NAO_ENCONTRADO);
    CONFERE(inventario.itens == NULL && intacto(&estoque));

    /* 101 itens passam do limite de 100. */
    char grande[101 * 5 + 1] = ""; /* "A1:1" + 100 x ",A1:1" */
    for (int i = 0; i < 101; ++i) strcat(grande, i == 0 ? "A1:1" : ",A1:1");
    CONFERE(inventario_preparar(&inventario, &estoque, grande) == RES_INVALIDO);
    CONFERE(intacto(&estoque));
    estoque_liberar(&estoque);
}

/* Preparar não muda nada; aplicar grava contagens e calcula a diferença com sinal. */
static void testar_aplicar(void)
{
    Estoque estoque;
    montar_estoque(&estoque);
    Inventario inventario;
    CONFERE(inventario_preparar(&inventario, &estoque, "A1:7,B2:5,C3:4") == RES_OK);
    CONFERE(inventario.quantidade == 3 && inventario_ajustes(&inventario) == 2);
    CONFERE(intacto(&estoque)); /* passo 1 (validar) ainda não mexeu no estoque */
    CONFERE(inventario.itens[0].produto == estoque_buscar(&estoque, "A1")); /* ponteiro para o nó */
    CONFERE(inventario.itens[0].saldo_anterior == 10 && inventario.itens[0].contagem == 7);
    CONFERE(inventario_diferenca(&inventario.itens[0]) == -3);
    CONFERE(inventario_diferenca(&inventario.itens[1]) == 0);
    CONFERE(inventario_diferenca(&inventario.itens[2]) == 4);
    inventario_aplicar(&inventario);
    CONFERE(estoque_buscar(&estoque, "A1")->quantidade == 7);
    CONFERE(estoque_buscar(&estoque, "B2")->quantidade == 5);
    CONFERE(estoque_buscar(&estoque, "C3")->quantidade == 4);
    inventario_liberar(&inventario);
    CONFERE(inventario.itens == NULL && inventario.quantidade == 0);

    /* Contagem zero e limite máximo são válidos. */
    CONFERE(inventario_preparar(&inventario, &estoque, "A1:0,B2:100000") == RES_OK);
    inventario_aplicar(&inventario);
    CONFERE(estoque_buscar(&estoque, "A1")->quantidade == 0);
    CONFERE(estoque_buscar(&estoque, "B2")->quantidade == 100000);
    inventario_liberar(&inventario);

    /* Exatamente 100 itens: aceito (todos diferentes não cabem; repetido é erro),
     * então conferimos o limite com 100 produtos reais. */
    Estoque cem;
    estoque_iniciar(&cem);
    char lista[100 * 10 + 1] = "";
    for (int i = 0; i < 100; ++i) {
        char codigo[8];
        snprintf(codigo, sizeof codigo, "P%03d", i);
        CONFERE(estoque_inserir(&cem, produto_criar(codigo, "Item", 100, 1, 0)) == RES_OK);
        char item[12];
        snprintf(item, sizeof item, "%s%s:2", i == 0 ? "" : ",", codigo);
        strcat(lista, item);
    }
    CONFERE(inventario_preparar(&inventario, &cem, lista) == RES_OK);
    CONFERE(inventario.quantidade == 100 && inventario_ajustes(&inventario) == 100);
    inventario_liberar(&inventario);
    estoque_liberar(&cem);
    estoque_liberar(&estoque);
}

/* Motivos de cada operação e regra da observação. */
static void testar_motivos_e_observacao(void)
{
    MotivoMovimento motivo = MOTIVO_NENHUM;
    CONFERE(motivo_de_texto("avaria", &motivo) == RES_OK && motivo == MOTIVO_AVARIA);
    CONFERE(motivo_vale_para_saida(motivo) && motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("vencimento", &motivo) == RES_OK && motivo_vale_para_saida(motivo) && !motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("uso_interno", &motivo) == RES_OK && motivo_vale_para_saida(motivo) && !motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("outro", &motivo) == RES_OK && motivo_vale_para_saida(motivo) && motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("erro_contagem", &motivo) == RES_OK && !motivo_vale_para_saida(motivo) && motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("perda_nao_registrada", &motivo) == RES_OK && !motivo_vale_para_saida(motivo) && motivo_vale_para_inventario(motivo));
    CONFERE(motivo_de_texto("idade", &motivo) == RES_OK && motivo == MOTIVO_IDADE && !motivo_vale_para_saida(motivo));
    CONFERE(motivo_de_texto("Avaria", &motivo) == RES_INVALIDO && motivo == MOTIVO_IDADE); /* não muda em erro */
    CONFERE(motivo_de_texto("", &motivo) == RES_INVALIDO);
    CONFERE(motivo_texto(MOTIVO_NENHUM) == NULL && strcmp(motivo_texto(MOTIVO_USO_INTERNO), "uso_interno") == 0);

    char cem[101];
    memset(cem, 'x', 100);
    cem[100] = '\0';
    CONFERE(observacao_validar("") == RES_OK);
    CONFERE(observacao_validar("caixa amassada") == RES_OK);
    CONFERE(observacao_validar(cem) == RES_OK);           /* 100 bytes: ok */
    CONFERE(observacao_validar("a;b") == RES_INVALIDO);
    CONFERE(observacao_validar("a\nb") == RES_INVALIDO);
    CONFERE(observacao_validar("a\rb") == RES_INVALIDO);
    char cento_e_um[102];
    memset(cento_e_um, 'x', 101);
    cento_e_um[101] = '\0';
    CONFERE(observacao_validar(cento_e_um) == RES_INVALIDO);
}

/* Log com campos novos ida e volta; linha antiga (7 campos) continua válida. */
static void testar_log_com_motivo(void)
{
    char arquivo[] = "/tmp/bip-inventario-XXXXXX";
    int fd = mkstemp(arquivo);
    CONFERE(fd >= 0);
    close(fd);
    Historico historico;
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    remove(historico.arquivo_movimentos);
    /* Linha antiga, sem motivo nem saldos (formato da C2). */
    FILE *antigo = fopen(historico.arquivo_movimentos, "w");
    CONFERE(antigo != NULL);
    fputs("M;1;1;100;5;A1;Cafe\n", antigo);
    fclose(antigo);

    Produto *cafe = produto_criar("A1", "Cafe", 250, 10, 2);
    CONFERE(cafe != NULL);
    CONFERE(historico_reservar(&historico, 3) == RES_OK);
    Movimento saida = movimento_criar(MOV_SAIDA, cafe, 2, 200);
    saida.motivo = MOTIVO_AVARIA;
    strcpy(saida.observacao, "caixa amassada");
    Movimento ajuste = movimento_criar(MOV_INVENTARIO, cafe, -3, 300);
    ajuste.motivo = MOTIVO_ERRO_CONTAGEM;
    ajuste.saldo_anterior = 8;
    ajuste.saldo_novo = 5;
    Movimento chamado = movimento_criar(MOV_ATENDENTE_CHAMADO, NULL, 0, 400);
    chamado.motivo = MOTIVO_IDADE;
    historico.proximo_evento = 2; /* o arquivo já tem o evento 1 */
    historico_registrar(&historico, &saida);
    historico_registrar(&historico, &ajuste);
    historico_registrar(&historico, &chamado);
    CONFERE(historico_salvar_movimentos(&historico) == RES_OK);
    historico_liberar(&historico);

    FilaMovimentos fila;
    PilhaVendas vendas;
    fila_iniciar(&fila);
    pilha_iniciar(&vendas);
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    CONFERE(historico_carregar(&historico, &vendas, &fila) == RES_OK);
    CONFERE(fila.quantidade == 4 && historico.proximo_evento == 5);
    const Movimento *lido = fila_obter_recente(&fila, 0);
    CONFERE(lido->tipo == MOV_ATENDENTE_CHAMADO && lido->motivo == MOTIVO_IDADE && lido->observacao[0] == '\0');
    lido = fila_obter_recente(&fila, 1);
    CONFERE(lido->tipo == MOV_INVENTARIO && lido->quantidade == -3 && lido->motivo == MOTIVO_ERRO_CONTAGEM);
    CONFERE(lido->saldo_anterior == 8 && lido->saldo_novo == 5);
    lido = fila_obter_recente(&fila, 2);
    CONFERE(lido->tipo == MOV_SAIDA && lido->motivo == MOTIVO_AVARIA && strcmp(lido->observacao, "caixa amassada") == 0);
    lido = fila_obter_recente(&fila, 3);
    CONFERE(lido->tipo == MOV_ENTRADA && lido->motivo == MOTIVO_NENHUM && lido->quantidade == 5);
    historico_liberar(&historico);

    /* Linhas inválidas: negativo fora do inventário, motivo desconhecido,
     * observação com mais de 100 bytes e saldo negativo são ignoradas. */
    FILE *ruim = fopen(historico.arquivo_movimentos, "a");
    CONFERE(ruim != NULL);
    fputs("M;10;2;500;-1;A1;Cafe;;;0;0\n", ruim);
    fputs("M;11;2;500;1;A1;Cafe;quebrado;;0;0\n", ruim);
    fputs("M;12;11;500;-1;A1;Cafe;avaria;;-1;0\n", ruim);
    fputs("M;13;2;500;1;A1;Cafe;avaria\n", ruim); /* 8 campos: nem antigo nem novo */
    fclose(ruim);
    fila_iniciar(&fila);
    CONFERE(historico_iniciar(&historico, arquivo, NULL) == RES_OK);
    CONFERE(historico_carregar(&historico, &vendas, &fila) == RES_OK);
    CONFERE(fila.quantidade == 4);
    historico_liberar(&historico);
    free(cafe);
    remove(historico.arquivo_movimentos);
    remove(historico.arquivo_vendas);
    remove(arquivo);
}

/* Roda os grupos de teste e informa quantas verificações passaram. */
int main(void)
{
    testar_falhas_nao_mudam_nada();
    testar_aplicar();
    testar_motivos_e_observacao();
    testar_log_com_motivo();
    printf("inventario: %d verificações OK\n", verificacoes);
    return 0;
}
