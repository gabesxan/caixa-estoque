/*
 * carrinho.h — MODEL do carrinho do caixa de autoatendimento.
 *
 * Estrutura de dados: LISTA SIMPLESMENTE ENCADEADA, na ordem em que os
 * itens foram passados no caixa (insere no fim).
 *
 * Ponto importante sobre PONTEIROS: o item NÃO copia o produto. Ele guarda
 * um ponteiro para o nó que já está na lista do estoque:
 *
 *   Carrinho.inicio -> [item: produto=*, qtd=2] -> NULL
 *                                    |
 *                                    v
 *   Estoque.inicio  -> [7891|Água] -> [7892|Café] -> NULL
 *
 * Assim, se o preço mudar no estoque, o carrinho já vê o preço novo.
 * O cuidado: o produto não pode ser removido do estoque enquanto estiver
 * no carrinho, senão o ponteiro ficaria "pendurado" (dangling pointer).
 * Por isso existe carrinho_contem().
 *
 * PRODUTO +18 E ATENDENTE (simulação, sem login):
 *   - "restrito_idade" é do PRODUTO: diz que ele exige conferência de idade.
 *   - "liberado" é do ITEM: diz que o atendente conferiu ESTA compra.
 *   Se a liberação ficasse no produto (nó compartilhado do estoque), ela
 *   "vazaria" para o próximo cliente, que passaria a comprar sem conferência.
 *   E por ficar em cada item (e não no carrinho inteiro), um +18 incluído
 *   DEPOIS da liberação entra bloqueado e pede nova conferência.
 *
 *   Carrinho: [Pão, liberado=0] -> [Cerveja(+18), liberado=1] -> [Vinho(+18), liberado=0]
 *                                                                 ^ ainda pendente
 */
#ifndef CARRINHO_H
#define CARRINHO_H

#include "produto.h"

#define QUANTIDADE_MAXIMA_ITEM 999

/* Motivo do chamado de atendente. NENHUM = não há chamado aberto. */
typedef enum {
    CHAMADO_NENHUM,
    CHAMADO_AJUDA,                 /* cliente pediu ajuda              */
    CHAMADO_IDADE                  /* conferência de idade (+18)       */
} ChamadoAtendente;

typedef struct ItemCarrinho {
    Produto *produto;              /* aponta para o produto do estoque */
    int quantidade;                /* unidades desse produto na compra */
    int liberado;                  /* 1 = atendente liberou este +18;
                                    * sempre começa em 0               */
    struct ItemCarrinho *proximo;  /* próximo item, ou NULL            */
} ItemCarrinho;

typedef struct {
    ItemCarrinho *inicio;          /* primeiro item passado no caixa   */
    ChamadoAtendente chamado;      /* chamado aberto ou CHAMADO_NENHUM */
} Carrinho;

void carrinho_iniciar(Carrinho *carrinho);

/* Procura o item pelo código do produto. NULL se não estiver no carrinho. */
ItemCarrinho *carrinho_buscar(const Carrinho *carrinho, const char *codigo);

/* Adiciona "quantidade" unidades. Se o produto já está no carrinho, soma.
 * Não deixa passar do que existe em estoque (RES_SEM_ESTOQUE). */
Resultado carrinho_adicionar(Carrinho *carrinho, Produto *produto,
                             int quantidade);

/* Troca a quantidade do item. Quantidade 0 remove o item. */
Resultado carrinho_alterar(Carrinho *carrinho, const char *codigo,
                           int nova_quantidade);

/* Remove o item e libera o nó (o produto do estoque continua intacto). */
Resultado carrinho_remover(Carrinho *carrinho, const char *codigo);

/* ---- Acesso por POSIÇÃO (inserir/remover em qualquer ponto da lista) ----
 * Posições contam a partir de 0, como num vetor:
 *
 *   posição:          0          1          2
 *   inicio -> [Arroz] -> [Banana] -> [Café] -> NULL
 *
 *   inserir "Doce" na posição 1:
 *   inicio -> [Arroz] -> [Doce] -> [Banana] -> [Café] -> NULL
 *
 * Numa lista encadeada não há índice: para chegar à posição p é preciso
 * andar p elos a partir do início (custo O(p)). Em compensação, inserir
 * ou remover no meio não desloca nada: só troca um ponteiro. */

/* Conta quantos ITENS (nós) a lista tem, não quantas unidades.
 * Parâmetro: carrinho a percorrer. Retorno: número de nós (0 se vazio). */
int carrinho_contar_itens(const Carrinho *carrinho);

/* Insere um item NOVO na posição "posicao" (0 = início, n = fim, onde n é
 * carrinho_contar_itens). Os itens a partir dessa posição andam uma casa.
 * Parâmetros: produto do estoque (o item guarda só o ponteiro), quantidade
 *   de 1 a QUANTIDADE_MAXIMA_ITEM e posição de 0 a n.
 * Retorno: RES_OK; RES_INVALIDO (produto NULL, quantidade ou posição fora
 *   do intervalo, total estoura int); RES_DUPLICADO (o produto já está no
 *   carrinho: cada produto ocupa uma só posição; para somar, use
 *   carrinho_adicionar); RES_SEM_ESTOQUE; RES_SEM_MEMORIA.
 * Em qualquer falha o carrinho fica exatamente como estava. */
Resultado carrinho_inserir_em(Carrinho *carrinho, Produto *produto,
                              int quantidade, int posicao);

/* Remove o item da posição "posicao" (0 a n-1) e libera o nó com free.
 * O produto apontado continua no estoque.
 * Retorno: RES_OK ou RES_INVALIDO (posição fora do intervalo). */
Resultado carrinho_remover_em(Carrinho *carrinho, int posicao);

/* 1 se algum item aponta para esse produto (compara ENDEREÇOS). */
int carrinho_contem(const Carrinho *carrinho, const Produto *produto);

int carrinho_vazio(const Carrinho *carrinho);
int carrinho_total_centavos(const Carrinho *carrinho);
int carrinho_total_unidades(const Carrinho *carrinho);

/* Libera todos os itens (cancelar compra ou depois do pagamento).
 * Também encerra o chamado de atendente: a compra acabou. */
void carrinho_esvaziar(Carrinho *carrinho);

/* 1 se há item +18 ainda não liberado (o pagamento fica bloqueado). */
int carrinho_pendente_atendente(const Carrinho *carrinho);

/* Abre (ou troca o motivo do) chamado. CHAMADO_NENHUM é RES_INVALIDO.
 * Não mexe nos itens, por isso é permitido com pagamento pendente. */
Resultado carrinho_chamar_atendente(Carrinho *carrinho, ChamadoAtendente motivo);

/* O atendente libera TODOS os itens +18 atuais e encerra o chamado.
 * Funciona mesmo sem chamado aberto. Devolve quantas UNIDADES +18 foram
 * liberadas agora (0 se não havia nada pendente). */
int carrinho_liberar_atendente(Carrinho *carrinho);

/* "ajuda" -> CHAMADO_AJUDA, "idade" -> CHAMADO_IDADE. Outro texto:
 * RES_INVALIDO e *motivo não muda. */
Resultado chamado_de_texto(const char *texto, ChamadoAtendente *motivo);

/* Texto do motivo para o JSON ("ajuda"/"idade"); NULL para CHAMADO_NENHUM. */
const char *chamado_texto(ChamadoAtendente motivo);

#endif /* CARRINHO_H */
