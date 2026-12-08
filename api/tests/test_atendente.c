/* test_atendente.c — produto +18, liberação por item e chamado de atendente.
 *
 * Cobre as regras da C3 no MODEL, sem HTTP:
 *   - item +18 novo entra NÃO liberado e bloqueia dinheiro, cartão e pix;
 *   - liberar libera só os itens +18 atuais e encerra o chamado;
 *   - item +18 incluído DEPOIS da liberação entra bloqueado de novo;
 *   - cancelar a compra (esvaziar) encerra o chamado;
 *   - a flag mora no ITEM: o mesmo produto num carrinho novo volta bloqueado. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "model/pagamento.h"

static int verificacoes;
/* Avalia uma vez e mostra linha/expressão em falha; não depende de NDEBUG. */
#define CONFERE(e) do { ++verificacoes; if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Valida 0/1 e recusa outros valores sem mudar o produto. */
static void testar_flag_do_produto(void)
{
    Produto *cerveja = produto_criar("CERV1", "Cerveja", 500, 10, 1);
    CONFERE(cerveja != NULL && cerveja->restrito_idade == 0); /* padrão: livre */
    CONFERE(produto_definir_restrito_idade(cerveja, 1) == RES_OK && cerveja->restrito_idade == 1);
    CONFERE(produto_definir_restrito_idade(cerveja, 2) == RES_INVALIDO && cerveja->restrito_idade == 1);
    CONFERE(produto_definir_restrito_idade(cerveja, -1) == RES_INVALIDO);
    CONFERE(produto_definir_restrito_idade(cerveja, 0) == RES_OK && cerveja->restrito_idade == 0);
    free(cerveja);
}

/* Converte motivo de/para texto e recusa motivos desconhecidos. */
static void testar_motivo_texto(void)
{
    ChamadoAtendente motivo = CHAMADO_NENHUM;
    CONFERE(chamado_de_texto("ajuda", &motivo) == RES_OK && motivo == CHAMADO_AJUDA);
    CONFERE(chamado_de_texto("idade", &motivo) == RES_OK && motivo == CHAMADO_IDADE);
    CONFERE(chamado_de_texto("outro", &motivo) == RES_INVALIDO && motivo == CHAMADO_IDADE);
    CONFERE(chamado_de_texto("", &motivo) == RES_INVALIDO);
    CONFERE(strcmp(chamado_texto(CHAMADO_AJUDA), "ajuda") == 0);
    CONFERE(strcmp(chamado_texto(CHAMADO_IDADE), "idade") == 0);
}

/* Fluxo completo: bloquear, liberar, novo item bloqueado, pagar e encerrar. */
static void testar_liberacao_e_pagamento(void)
{
    Estoque estoque;
    Carrinho carrinho;
    Pagamento pagamento;
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    estoque_iniciar(&estoque);
    carrinho_iniciar(&carrinho);
    pagamento_iniciar(&pagamento);
    pilha_iniciar(&vendas);
    fila_iniciar(&movimentos);

    Produto *pao = produto_criar("PAO1", "Pao", 100, 10, 1);
    Produto *cerveja = produto_criar("CERV1", "Cerveja", 500, 10, 1);
    Produto *vinho = produto_criar("VINHO1", "Vinho", 3000, 5, 1);
    CONFERE(pao && cerveja && vinho);
    CONFERE(produto_definir_restrito_idade(cerveja, 1) == RES_OK);
    CONFERE(produto_definir_restrito_idade(vinho, 1) == RES_OK);
    CONFERE(estoque_inserir(&estoque, pao) == RES_OK);
    CONFERE(estoque_inserir(&estoque, cerveja) == RES_OK);
    CONFERE(estoque_inserir(&estoque, vinho) == RES_OK);
    const Venda *venda = NULL;

    /* Carrinho sem +18: nada pendente, nenhum chamado. */
    CONFERE(carrinho.chamado == CHAMADO_NENHUM);
    CONFERE(carrinho_adicionar(&carrinho, pao, 1) == RES_OK);
    CONFERE(!carrinho_pendente_atendente(&carrinho));

    /* Item +18 entra bloqueado e trava TODAS as formas de pagamento. */
    CONFERE(carrinho_adicionar(&carrinho, cerveja, 2) == RES_OK);
    CONFERE(carrinho_buscar(&carrinho, "CERV1")->liberado == 0);
    CONFERE(carrinho_pendente_atendente(&carrinho));
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos, PAGAMENTO_DINHEIRO, 5000, &venda) == RES_AGUARDANDO_ATENDENTE);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_CARTAO) == RES_AGUARDANDO_ATENDENTE);
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_AGUARDANDO_ATENDENTE);
    CONFERE(pagamento.estado == PAGAMENTO_NENHUM && cerveja->quantidade == 10 && vendas.tamanho == 0);

    /* Chamado por idade; motivo inválido não muda o chamado atual. */
    CONFERE(carrinho_chamar_atendente(&carrinho, CHAMADO_IDADE) == RES_OK);
    CONFERE(carrinho.chamado == CHAMADO_IDADE);
    CONFERE(carrinho_chamar_atendente(&carrinho, CHAMADO_NENHUM) == RES_INVALIDO);
    CONFERE(carrinho.chamado == CHAMADO_IDADE);

    /* Liberar: devolve as unidades +18 liberadas (2) e encerra o chamado. */
    CONFERE(carrinho_liberar_atendente(&carrinho) == 2);
    CONFERE(carrinho.chamado == CHAMADO_NENHUM);
    CONFERE(carrinho_buscar(&carrinho, "CERV1")->liberado == 1);
    CONFERE(carrinho_buscar(&carrinho, "PAO1")->liberado == 0); /* não é +18: nada a liberar */
    CONFERE(!carrinho_pendente_atendente(&carrinho));

    /* Somar unidades num item JÁ liberado mantém a liberação (a pessoa já foi conferida). */
    CONFERE(carrinho_adicionar(&carrinho, cerveja, 1) == RES_OK);
    CONFERE(carrinho_buscar(&carrinho, "CERV1")->liberado == 1);

    /* Item +18 NOVO depois da liberação entra bloqueado. */
    CONFERE(carrinho_adicionar(&carrinho, vinho, 1) == RES_OK);
    CONFERE(carrinho_buscar(&carrinho, "VINHO1")->liberado == 0);
    CONFERE(carrinho_pendente_atendente(&carrinho));
    CONFERE(caixa_finalizar(&carrinho, &vendas, &movimentos, PAGAMENTO_DINHEIRO, 5000, &venda) == RES_AGUARDANDO_ATENDENTE);

    /* Liberar sem chamado aberto também funciona (atendente passou por perto). */
    CONFERE(carrinho_liberar_atendente(&carrinho) == 1);
    CONFERE(!carrinho_pendente_atendente(&carrinho));

    /* Produto vira +18 enquanto está no carrinho: o item aponta para o nó do
     * estoque, então a regra enxerga a mudança na hora. */
    CONFERE(produto_definir_restrito_idade(pao, 1) == RES_OK);
    CONFERE(carrinho_pendente_atendente(&carrinho));
    CONFERE(carrinho_liberar_atendente(&carrinho) == 1);

    /* Com pagamento pendente, chamar e liberar não mexem nos itens: permitidos. */
    CONFERE(pagamento_solicitar(&pagamento, &carrinho, PAGAMENTO_PIX) == RES_OK);
    CONFERE(carrinho_chamar_atendente(&carrinho, CHAMADO_AJUDA) == RES_OK);
    CONFERE(carrinho_liberar_atendente(&carrinho) == 0); /* todos já liberados */
    CONFERE(pagamento_aprovar(&pagamento, &carrinho, &vendas, &movimentos, &venda) == RES_OK);
    CONFERE(venda != NULL && vendas.tamanho == 1);
    CONFERE(cerveja->quantidade == 7 && vinho->quantidade == 4 && pao->quantidade == 9);
    CONFERE(carrinho_vazio(&carrinho) && carrinho.chamado == CHAMADO_NENHUM);

    /* A flag é do ITEM, não do produto: o próximo cliente começa bloqueado. */
    CONFERE(carrinho_adicionar(&carrinho, cerveja, 1) == RES_OK);
    CONFERE(carrinho_pendente_atendente(&carrinho));

    /* Cancelar a compra (esvaziar) encerra o chamado aberto. */
    CONFERE(carrinho_chamar_atendente(&carrinho, CHAMADO_IDADE) == RES_OK);
    carrinho_esvaziar(&carrinho);
    CONFERE(carrinho.chamado == CHAMADO_NENHUM && !carrinho_pendente_atendente(&carrinho));

    /* Remover o único item +18 tira a pendência. */
    CONFERE(carrinho_adicionar(&carrinho, vinho, 1) == RES_OK);
    CONFERE(carrinho_pendente_atendente(&carrinho));
    CONFERE(carrinho_remover(&carrinho, "VINHO1") == RES_OK);
    CONFERE(!carrinho_pendente_atendente(&carrinho));

    carrinho_esvaziar(&carrinho);
    pilha_liberar(&vendas);
    estoque_liberar(&estoque);
}

/* Roda os grupos de teste e informa quantas verificações passaram. */
int main(void)
{
    testar_flag_do_produto();
    testar_motivo_texto();
    testar_liberacao_e_pagamento();
    printf("atendente: %d verificações OK\n", verificacoes);
    return 0;
}
