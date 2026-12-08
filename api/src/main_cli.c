/* main_cli.c — DEMONSTRAÇÃO NO TERMINAL (Modalidade 1 da prova).
 *
 * Papel: o mesmo MODEL da API, sem servidor HTTP. Um menu numerado mostra
 * cada estrutura de dados agindo, com uma etiqueta na frente da mensagem:
 *
 *   [FILA]     fila de clientes dinâmica (FIFO, malloc/free)   fila_clientes.h
 *   [LISTA]    carrinho: lista encadeada com inserir/remover
 *              em QUALQUER posição                             carrinho.h
 *   [ESTOQUE]  lista encadeada ORDENADA de produtos            produto.h
 *   [PILHA]    pilha de vendas (LIFO)                          venda.h
 *   [CIRCULAR] fila circular das 50 últimas movimentações      movimentacao.h
 *   [GULOSO]   troco em cédulas e moedas                       venda.h
 *
 * Uso: bip-cli [arquivo.csv]   (padrão: data/produtos-demo.csv)
 * O arquivo só é LIDO: a demonstração não grava nada no disco. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/caixa.h"
#include "model/fila_clientes.h"
#include "model/persistencia.h"

#define TAM_LINHA 128

/* Estado da demonstração. "atendido" aponta para o cliente que saiu da
 * fila e está no caixa; a posse dele é nossa até cliente_liberar. */
typedef struct {
    Estoque estoque;
    FilaClientes fila;
    Cliente *atendido;       /* NULL = caixa livre */
    PilhaVendas vendas;
    FilaMovimentos movimentos;
} Demo;

/* Lê uma linha do teclado sem o '\n'. Retorno: 1 se leu, 0 no fim da entrada. */
static int ler_linha(const char *pergunta, char linha[TAM_LINHA])
{
    printf("%s", pergunta);
    fflush(stdout);
    if (fgets(linha, TAM_LINHA, stdin) == NULL) return 0;
    linha[strcspn(linha, "\r\n")] = '\0'; /* corta a quebra de linha */
    return 1;
}

/* Lê um inteiro. Retorno: 1 se a linha era um número, 0 caso contrário. */
static int ler_inteiro(const char *pergunta, int *saida)
{
    char linha[TAM_LINHA];
    if (!ler_linha(pergunta, linha)) return 0;
    char *fim;
    long valor = strtol(linha, &fim, 10);
    if (fim == linha || *fim != '\0' || valor < -1000000000L || valor > 1000000000L) return 0;
    *saida = (int)valor;
    return 1;
}

/* Imprime centavos como "R$ 12,34". */
static void imprimir_reais(int centavos)
{
    printf("R$ %d,%02d", centavos / 100, centavos % 100);
}

/* Confere se há alguém no caixa; avisa quando não há. Retorno: 1 se há. */
static int tem_cliente_no_caixa(const Demo *demo)
{
    if (demo->atendido != NULL) return 1;
    printf("Caixa livre: chame o próximo cliente (opção 3).\n");
    return 0;
}

/* 1 — ENQUEUE: o cliente entra no FIM da fila. */
static void cliente_entrar(Demo *demo)
{
    char nome[TAM_LINHA];
    if (!ler_linha("Nome do cliente: ", nome)) return;
    const Cliente *entrou = NULL; /* &entrou (const Cliente **): saída emprestada; a fila continua dona. */
    Resultado r = fila_clientes_entrar(&demo->fila, nome, &entrou);
    if (r != RES_OK) { printf("Erro: %s\n", resultado_mensagem(r)); return; }
    printf("[FILA] enqueue %s (senha %d) -> %d na fila\n",
           entrou->nome, entrou->senha, fila_clientes_tamanho(&demo->fila));
}

/* 2 — percorre a fila do início ao fim, seguindo os ponteiros "proximo". */
static void ver_fila(const Demo *demo)
{
    if (fila_clientes_vazia(&demo->fila)) { printf("[FILA] vazia\n"); return; }
    printf("[FILA] início ->");
    for (const Cliente *c = demo->fila.inicio; c != NULL; c = c->proximo) {
        printf(" [%s #%d] ->", c->nome, c->senha);
    }
    printf(" NULL   (próximo: %s)\n", fila_clientes_proximo(&demo->fila)->nome);
}

/* 3 — DEQUEUE: tira o primeiro da fila e leva ao caixa. */
static void chamar_proximo(Demo *demo)
{
    if (demo->atendido != NULL) {
        printf("Ainda há cliente no caixa (%s): pague ou desista antes.\n", demo->atendido->nome);
        return;
    }
    /* DEQUEUE: a posse do nó passa da fila para demo->atendido até cliente_liberar. */
    demo->atendido = fila_clientes_chamar(&demo->fila);
    if (demo->atendido == NULL) { printf("[FILA] vazia: ninguém para chamar\n"); return; }
    printf("[FILA] dequeue %s (senha %d) -> no caixa; restam %d\n",
           demo->atendido->nome, demo->atendido->senha, fila_clientes_tamanho(&demo->fila));
}

/* Procura o produto pelo código na lista ordenada do estoque. */
static Produto *pedir_produto(Demo *demo)
{
    char codigo[TAM_LINHA];
    if (!ler_linha("Código de barras: ", codigo)) return NULL;
    Produto *p = estoque_buscar(&demo->estoque, codigo);
    if (p == NULL) { printf("[ESTOQUE] código %s não encontrado\n", codigo); return NULL; }
    printf("[ESTOQUE] achou %s, ", p->nome);
    imprimir_reais(p->preco_centavos);
    printf(", %d em estoque%s\n", p->quantidade, p->restrito_idade ? ", +18" : "");
    return p;
}

/* Avisa quando o item +18 ficou bloqueado esperando o atendente. */
static void avisar_mais18(const Produto *p)
{
    if (p->restrito_idade) printf("  +18: o pagamento fica bloqueado até o atendente liberar (opção 11).\n");
}

/* 4 — bipar: insere no FIM do carrinho (ou soma, se o produto já está lá). */
static void bipar(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    Produto *p = pedir_produto(demo);
    if (p == NULL) return;
    Resultado r = carrinho_adicionar(&demo->atendido->carrinho, p, 1);
    if (r != RES_OK) { printf("Erro: %s\n", resultado_mensagem(r)); return; }
    printf("[LISTA] %s no carrinho (fim da lista)\n", p->nome);
    avisar_mais18(p);
}

/* 5 — inserir em qualquer posição: anda "posicao" elos e troca um ponteiro. */
static void inserir_posicao(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    Produto *p = pedir_produto(demo);
    if (p == NULL) return;
    int posicao, quantidade;
    if (!ler_inteiro("Posição (0 = início): ", &posicao) ||
        !ler_inteiro("Quantidade: ", &quantidade)) { printf("Número inválido.\n"); return; }
    Resultado r = carrinho_inserir_em(&demo->atendido->carrinho, p, quantidade, posicao);
    if (r != RES_OK) { printf("Erro: %s\n", resultado_mensagem(r)); return; }
    printf("[LISTA] %d x %s inserido na posição %d\n", quantidade, p->nome, posicao);
    avisar_mais18(p);
}

/* 6 — remover de qualquer posição: desliga o nó e dá free. */
static void remover_posicao(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    int posicao;
    if (!ler_inteiro("Posição a remover: ", &posicao)) { printf("Número inválido.\n"); return; }
    Resultado r = carrinho_remover_em(&demo->atendido->carrinho, posicao);
    if (r != RES_OK) { printf("Erro: %s\n", resultado_mensagem(r)); return; }
    printf("[LISTA] item da posição %d removido (free); o produto continua no estoque\n", posicao);
}

/* 7 — mostra o carrinho com as posições e o total. */
static void ver_carrinho(const Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    const Carrinho *c = &demo->atendido->carrinho;
    printf("[LISTA] carrinho de %s:\n", demo->atendido->nome);
    if (carrinho_vazio(c)) { printf("  (vazio)\n"); return; }
    int posicao = 0;
    for (const ItemCarrinho *i = c->inicio; i != NULL; i = i->proximo, ++posicao) {
        printf("  %d: %d x %-32s ", posicao, i->quantidade, i->produto->nome);
        imprimir_reais(i->produto->preco_centavos * i->quantidade);
        if (i->produto->restrito_idade) printf(i->liberado ? "  (+18 liberado)" : "  (+18 BLOQUEADO)");
        printf("\n");
    }
    printf("  Total: ");
    imprimir_reais(carrinho_total_centavos(c));
    printf("\n");
}

/* 8 — pagar em dinheiro: caixa_finalizar baixa o estoque, registra a
 * movimentação (fila circular) e empilha a venda (pilha). */
static void pagar(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    int total = carrinho_total_centavos(&demo->atendido->carrinho);
    printf("Total: ");
    imprimir_reais(total);
    printf("\n");
    int recebido;
    if (!ler_inteiro("Valor recebido em centavos (ex.: 5000 = R$ 50,00): ", &recebido)) {
        printf("Número inválido.\n");
        return;
    }
    const Venda *venda = NULL; /* &venda (const Venda **): saída emprestada; a pilha é dona da venda. */
    Resultado r = caixa_finalizar(&demo->atendido->carrinho, &demo->vendas, &demo->movimentos,
                                  PAGAMENTO_DINHEIRO, recebido, &venda);
    if (r != RES_OK) { printf("Erro: %s\n", resultado_mensagem(r)); return; }
    printf("[PILHA] push venda #%d (", venda->id);
    imprimir_reais(venda->total_centavos);
    printf(") -> %d venda(s) na pilha\n", demo->vendas.tamanho);
    printf("[CIRCULAR] %d item(ns) registrados como venda\n", venda->qtd_itens);
    if (venda->troco_centavos > 0) {
        int qtd[QTD_VALORES_TROCO];
        troco_decompor(venda->troco_centavos, qtd);
        printf("[GULOSO] troco ");
        imprimir_reais(venda->troco_centavos);
        printf(":");
        for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
            if (qtd[i] == 0) continue;
            printf(" %dx ", qtd[i]);
            imprimir_reais(VALORES_TROCO[i]);
        }
        printf("\n");
    }
    printf("%s atendido(a). Caixa livre.\n", demo->atendido->nome);
    cliente_liberar(demo->atendido); /* devolve o nó do cliente (free) */
    demo->atendido = NULL;
}

/* 9 — PEEK na pilha: a venda mais recente, sem desempilhar. */
static void ultima_venda(const Demo *demo)
{
    const Venda *v = pilha_topo(&demo->vendas);
    if (v == NULL) { printf("[PILHA] vazia\n"); return; }
    printf("[PILHA] topo: venda #%d, %d item(ns), total ", v->id, v->qtd_itens);
    imprimir_reais(v->total_centavos);
    printf("\n");
    for (int i = 0; i < v->qtd_itens; ++i) {
        printf("  %d x %s\n", v->itens[i].quantidade, v->itens[i].nome);
    }
}

/* 10 — as movimentações mais recentes da fila circular. */
static void ver_movimentos(const Demo *demo)
{
    printf("[CIRCULAR] %d de %d posições ocupadas, início no índice %d\n",
           demo->movimentos.quantidade, CAPACIDADE_MOVIMENTOS, demo->movimentos.inicio);
    for (int i = 0; i < 10; ++i) {
        const Movimento *m = fila_obter_recente(&demo->movimentos, i);
        if (m == NULL) break;
        printf("  %-10s %3d x %s\n", tipo_movimento_texto(m->tipo), m->quantidade, m->nome);
    }
}

/* 11 — o atendente confere a idade e libera os itens +18 do carrinho. */
static void liberar_atendente(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    int unidades = carrinho_liberar_atendente(&demo->atendido->carrinho);
    printf("Atendente liberou %d unidade(s) +18.\n", unidades);
}

/* 12 — desistir: esvazia o carrinho (free em cada item) e libera o cliente. */
static void desistir(Demo *demo)
{
    if (!tem_cliente_no_caixa(demo)) return;
    printf("[LISTA] carrinho de %s esvaziado; cliente saiu\n", demo->atendido->nome);
    cliente_liberar(demo->atendido);
    demo->atendido = NULL;
}

static void mostrar_menu(void)
{
    printf("\n===== Bip! no terminal =====\n"
           " 1 Cliente entra na fila        7 Ver carrinho\n"
           " 2 Ver fila                     8 Pagar em dinheiro\n"
           " 3 Chamar próximo ao caixa      9 Última venda (topo da pilha)\n"
           " 4 Bipar produto (fim)         10 Últimas movimentações\n"
           " 5 Inserir item numa posição   11 Atendente libera +18\n"
           " 6 Remover item de uma posição 12 Cliente desiste\n"
           " 0 Sair (libera toda a memória)\n");
}

/* Ponto de entrada: carrega o estoque, roda o menu e libera tudo ao sair. */
int main(int argc, char **argv)
{
    const char *arquivo = argc > 1 ? argv[1] : "data/produtos-demo.csv";
    Demo demo;
    estoque_iniciar(&demo.estoque);
    fila_clientes_iniciar(&demo.fila);
    demo.atendido = NULL;
    pilha_iniciar(&demo.vendas);
    fila_iniciar(&demo.movimentos);
    Resultado carga = persistencia_carregar(&demo.estoque, arquivo);
    if (carga != RES_OK) {
        fprintf(stderr, "Não foi possível carregar %s: %s\n", arquivo, resultado_mensagem(carga));
        estoque_liberar(&demo.estoque);
        return EXIT_FAILURE;
    }
    int produtos = 0;
    for (const Produto *p = demo.estoque.inicio; p != NULL; p = p->proximo) ++produtos;
    printf("[ESTOQUE] %d produtos carregados de %s (lista ordenada por código)\n", produtos, arquivo);

    int opcao = -1;
    while (opcao != 0) {
        mostrar_menu();
        if (!ler_inteiro("Opção: ", &opcao)) {
            if (feof(stdin)) break; /* fim da entrada (roteiro por arquivo) */
            printf("Digite um número do menu.\n");
            continue;
        }
        switch (opcao) {
        case 1: cliente_entrar(&demo); break;
        case 2: ver_fila(&demo); break;
        case 3: chamar_proximo(&demo); break;
        case 4: bipar(&demo); break;
        case 5: inserir_posicao(&demo); break;
        case 6: remover_posicao(&demo); break;
        case 7: ver_carrinho(&demo); break;
        case 8: pagar(&demo); break;
        case 9: ultima_venda(&demo); break;
        case 10: ver_movimentos(&demo); break;
        case 11: liberar_atendente(&demo); break;
        case 12: desistir(&demo); break;
        case 0: break;
        default: printf("Opção inexistente.\n");
        }
    }
    /* Ordem de liberação: primeiro quem APONTA para produtos (carrinhos),
     * depois as vendas e, por último, os produtos do estoque. */
    cliente_liberar(demo.atendido);
    fila_clientes_liberar(&demo.fila);
    pilha_liberar(&demo.vendas);
    estoque_liberar(&demo.estoque);
    printf("Memória liberada. Até a próxima!\n");
    return EXIT_SUCCESS;
}
