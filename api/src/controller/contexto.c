/* contexto.c — ciclo de vida do estado MVC e tradução comum de campos. */
#include <stdio.h>
#include "contexto.h"
#include "http/formulario.h"

/* Inicializa todas as estruturas recebidas e guarda o caminho; sem retorno. */
void contexto_iniciar(Contexto *contexto, const char *arquivo_csv)
{
    estoque_iniciar(&contexto->estoque);
    carrinho_iniciar(&contexto->carrinho);
    pilha_iniciar(&contexto->vendas);
    fila_iniciar(&contexto->movimentos);
    contexto->arquivo_csv = arquivo_csv;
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

/* Libera o contexto recebido; referências do carrinho saem antes dos produtos. */
void contexto_liberar(Contexto *contexto)
{
    carrinho_esvaziar(&contexto->carrinho);
    pilha_liberar(&contexto->vendas);
    estoque_liberar(&contexto->estoque);
}

/* Lê campo numérico; ausente usa padrão só quando opcional, demais erros INVALIDO. */
Resultado campo_inteiro(const char *corpo, const char *nome, int opcional, int padrao, int *saida)
{
    char texto[32];
    Resultado resultado = formulario_campo(corpo, nome, texto, sizeof texto);
    if (resultado == RES_NAO_ENCONTRADO && opcional) {
        *saida = padrao;
        return RES_OK;
    }
    if (resultado != RES_OK) return RES_INVALIDO;
    return formulario_inteiro(texto, saida);
}
