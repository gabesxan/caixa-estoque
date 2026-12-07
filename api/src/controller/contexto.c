/* contexto.c — ESTADO COMPARTILHADO do MVC: cria, salva e libera tudo.
 *
 * Papel no MVC: o Contexto é a "mesa de trabalho" que os controllers recebem.
 * Ele junta as estruturas de dados do model (estoque, carrinho, vendas e
 * movimentos) e o caminho do arquivo CSV. Aqui ficam só funções de apoio:
 * iniciar, salvar, liberar e ler campos numéricos com regra comum. */
#include <stdio.h>
#include "contexto.h"
#include "http/formulario.h"

/* Prepara as quatro estruturas do model como vazias e guarda o caminho do CSV.
 * Cada estrutura usa uma TAD diferente: lista (estoque), lista com ponteiros
 * para o estoque (carrinho), pilha (vendas: o último a entrar sai primeiro)
 * e fila circular (movimentos). Não devolve valor. */
void contexto_iniciar(Contexto *contexto, const char *arquivo_csv)
{
    estoque_iniciar(&contexto->estoque);
    carrinho_iniciar(&contexto->carrinho);
    pilha_iniciar(&contexto->vendas);
    fila_iniciar(&contexto->movimentos);
    contexto->arquivo_csv = arquivo_csv; /* Guarda o endereço do texto, sem copiar. */
}

/* Salva a cópia CSV do contexto; sem retorno. Decisão didática do CTO:
 * memória é a fonte da verdade. Não desfazemos venda, pilha ou fila se
 * o disco falhar; a próxima gravação ou o encerramento tenta novamente. */
void contexto_salvar(const Contexto *contexto)
{
    if (persistencia_salvar(&contexto->estoque, contexto->arquivo_csv) != RES_OK) {
        fprintf(stderr, "aviso: não foi possível salvar %s\n", contexto->arquivo_csv);
    }
}

/* Libera toda a memória do contexto. A ORDEM importa: primeiro o carrinho
 * (que só APONTA para produtos), depois a pilha de vendas, e por último o
 * estoque, que é dono dos produtos e os libera. Se liberássemos o estoque
 * antes, o carrinho ficaria com ponteiros para memória já liberada. */
void contexto_liberar(Contexto *contexto)
{
    carrinho_esvaziar(&contexto->carrinho);
    pilha_liberar(&contexto->vendas);
    estoque_liberar(&contexto->estoque);
}

/* Lê um campo numérico do corpo do formulário.
 *   opcional = 1 → se o campo não existir, usa "padrao" e devolve RES_OK;
 *   opcional = 0 → campo ausente também é erro (RES_INVALIDO).
 * O valor lido vai para "saida". Retorno: RES_OK ou RES_INVALIDO. */
Resultado campo_inteiro(const char *corpo, const char *nome, int opcional, int padrao, int *saida)
{
    char texto[32]; /* Cabe qualquer int com sinal e o '\0'. */
    Resultado resultado = formulario_campo(corpo, nome, texto, sizeof texto);
    if (resultado == RES_NAO_ENCONTRADO && opcional) {
        *saida = padrao;
        return RES_OK;
    }
    if (resultado != RES_OK) return RES_INVALIDO;
    return formulario_inteiro(texto, saida); /* Converte o texto em int, com checagem. */
}
