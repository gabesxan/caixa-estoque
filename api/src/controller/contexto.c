/* contexto.c — ESTADO COMPARTILHADO do MVC: cria, salva e libera tudo.
 *
 * Papel no MVC: o Contexto é a "mesa de trabalho" que os controllers recebem.
 * Ele junta as estruturas de dados do model (estoque, carrinho, vendas e
 * movimentos) e o caminho do arquivo CSV. Aqui ficam só funções de apoio:
 * iniciar, salvar, liberar e ler campos numéricos com regra comum. */
#include <stdio.h>
#include <string.h>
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
    pagamento_iniciar(&contexto->pagamento);
    pilha_iniciar(&contexto->vendas);
    fila_iniciar(&contexto->movimentos);
    contexto->gravacao_ok = 1;
    contexto->caminhos_ok = historico_iniciar(&contexto->historico, arquivo_csv, NULL) == RES_OK;
    contexto->arquivo_csv = arquivo_csv; /* Guarda o endereço do texto, sem copiar. */
    fila_clientes_iniciar(&contexto->fila);
    contexto->atendido = NULL; /* caixa livre */
}

void contexto_encerrar_atendimento(Contexto *contexto)
{
    cliente_liberar(contexto->atendido); /* aceita NULL */
    /* Dequeue O(1): a posse do próximo nó passa da fila para o contexto.
     * Com a fila vazia, fila_clientes_chamar devolve NULL (caixa livre). */
    contexto->atendido = fila_clientes_chamar(&contexto->fila);
}

/* Grava primeiro a venda (evidência do pagamento), depois estoque e eventos.
 * NÃO há transação atômica entre arquivos: qualquer um pode falhar sozinho.
 * A memória continua sendo a fonte da verdade; os cursores só avançam quando
 * cada append confirma fflush/ferror/fclose. Próxima gravação tenta pendências. */
void contexto_salvar(Contexto *contexto)
{
    Resultado vendas = historico_salvar_vendas(&contexto->historico, &contexto->vendas);
    Resultado estoque = persistencia_salvar(&contexto->estoque, contexto->arquivo_csv);
    Resultado eventos = historico_salvar_movimentos(&contexto->historico);
    contexto->gravacao_ok = contexto->caminhos_ok && vendas == RES_OK && estoque == RES_OK && eventos == RES_OK;
    if (!contexto->gravacao_ok) {
        fprintf(stderr, "aviso: não foi possível salvar em disco; pendências continuam na memória\n");
    }
}

/* Reserva posições de eventos no contexto; devolve resultado antes da mutação. */
Resultado contexto_reservar_eventos(Contexto *contexto, size_t quantidade)
{
    return historico_reservar(&contexto->historico, quantidade);
}

/* Registra cópia de produto (ou cancelamento sem produto) na fila e nas pendências. */
void contexto_registrar(Contexto *contexto, TipoMovimento tipo, const Produto *produto, int quantidade)
{
    Movimento movimento = movimento_criar(tipo, produto, quantidade, time(NULL));
    contexto_registrar_movimento(contexto, &movimento);
}

/* Registra um movimento já completo (com motivo, observação ou saldos):
 * cópia na fila circular (tela) e no vetor pendente do log (disco). */
void contexto_registrar_movimento(Contexto *contexto, const Movimento *movimento)
{
    fila_adicionar(&contexto->movimentos, movimento);
    historico_registrar(&contexto->historico, movimento);
}

/* Copia todos os itens pagos para pendências, inclusive vendas com mais de 50 itens.
 * A fila já foi preenchida pelo model; não a usamos como fonte do log completo. */
void contexto_registrar_venda(Contexto *contexto, const Venda *venda)
{
    for (int i = 0; i < venda->qtd_itens; ++i) {
        const ItemVenda *item = &venda->itens[i];
        Movimento movimento = movimento_criar(MOV_VENDA, NULL, item->quantidade, venda->data);
        strcpy(movimento.codigo, item->codigo); /* a venda guarda cópias, não ponteiros */
        strcpy(movimento.nome, item->nome);
        historico_registrar(&contexto->historico, &movimento);
    }
}

/* Libera toda a memória do contexto. A ORDEM importa: primeiro o carrinho
 * (que só APONTA para produtos), depois a pilha de vendas, e por último o
 * estoque, que é dono dos produtos e os libera. Se liberássemos o estoque
 * antes, o carrinho ficaria com ponteiros para memória já liberada. */
void contexto_liberar(Contexto *contexto)
{
    historico_liberar(&contexto->historico);
    cliente_liberar(contexto->atendido);       /* cliente no caixa */
    contexto->atendido = NULL;
    fila_clientes_liberar(&contexto->fila);    /* clientes que ainda esperam */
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

/* Lê o motivo obrigatório. "permitido" é um PONTEIRO PARA FUNÇÃO: a saída
 * passa motivo_vale_para_saida e o inventário passa motivo_vale_para_inventario,
 * reaproveitando a mesma leitura com regras diferentes.
 * Retorno: RES_OK com *saida preenchido, ou RES_INVALIDO (ausente,
 * desconhecido ou não permitido nesta operação). */
Resultado campo_motivo(const char *corpo, MotivoPermitido permitido, MotivoMovimento *saida)
{
    char texto[32];
    MotivoMovimento motivo = MOTIVO_NENHUM;
    if (formulario_campo(corpo, "motivo", texto, sizeof texto) != RES_OK ||
        motivo_de_texto(texto, &motivo) != RES_OK || !permitido(motivo)) {
        return RES_INVALIDO;
    }
    *saida = motivo;
    return RES_OK;
}

/* Lê a observação opcional para "saida" (vetor do chamador). Ausente vira "".
 * O buffer tem 1 byte a mais que o limite: se o texto encher o buffer,
 * observacao_validar percebe que passou de 100 bytes.
 * Retorno: RES_OK ou RES_INVALIDO. */
Resultado campo_observacao(const char *corpo, char saida[TAM_OBSERVACAO])
{
    char texto[TAM_OBSERVACAO + 1];
    Resultado resultado = formulario_campo(corpo, "observacao", texto, sizeof texto);
    if (resultado == RES_NAO_ENCONTRADO) { saida[0] = '\0'; return RES_OK; }
    if (resultado != RES_OK || observacao_validar(texto) != RES_OK) return RES_INVALIDO;
    strcpy(saida, texto); /* cabe: validado com menos de TAM_OBSERVACAO bytes */
    return RES_OK;
}
