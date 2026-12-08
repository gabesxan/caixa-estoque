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

/* Inicializa o carrinho vazio (inicio = NULL, chamado = CHAMADO_NENHUM).
 * Parâmetro: carrinho (memória do chamador). Sem retorno. Custo O(1). */
void carrinho_iniciar(Carrinho *carrinho);

/* Procura o item pelo código do produto. Custo O(n).
 * Parâmetros: carrinho e código a buscar.
 * Retorno: ponteiro emprestado para o item (o carrinho continua dono)
 *   ou NULL se não estiver no carrinho. */
ItemCarrinho *carrinho_buscar(const Carrinho *carrinho, const char *codigo);

/* Adiciona "quantidade" unidades (1 a QUANTIDADE_MAXIMA_ITEM) ao carrinho.
 * Se o produto já está na lista, soma na quantidade existente; senão aloca
 * um ItemCarrinho no fim da lista guardando apenas o ponteiro emprestado
 * para "produto" (o carrinho é dono do item, não do produto). Custo O(n).
 * Retorno: RES_OK, RES_INVALIDO (produto NULL, quantidade fora do limite
 *   ou total estoura int), RES_SEM_ESTOQUE ou RES_SEM_MEMORIA.
 * Em falha o carrinho não muda. */
Resultado carrinho_adicionar(Carrinho *carrinho, Produto *produto,
                             int quantidade);

/* Troca a quantidade do item identificado por "codigo" (0 a
 * QUANTIDADE_MAXIMA_ITEM). Quantidade 0 remove e libera o nó do item.
 * O produto do estoque não é alterado. Custo O(n).
 * Retorno: RES_OK, RES_INVALIDO, RES_NAO_ENCONTRADO ou RES_SEM_ESTOQUE. */
Resultado carrinho_alterar(Carrinho *carrinho, const char *codigo,
                           int nova_quantidade);

/* Remove o item pelo código e libera só o nó ItemCarrinho com free
 * (o produto do estoque continua intacto). Custo O(n).
 * Retorno: RES_OK ou RES_NAO_ENCONTRADO. */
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

/* Conta quantos ITENS (nós) a lista tem, não quantas unidades. Custo O(n).
 * Parâmetro: carrinho a percorrer. Retorno: número de nós (0 se vazio). */
int carrinho_contar_itens(const Carrinho *carrinho);

/* Insere um item NOVO na posição "posicao" (0 = início, n = fim, onde n é
 * carrinho_contar_itens). Os itens a partir dessa posição andam uma casa.
 * Parâmetros: produto do estoque (o item guarda só o ponteiro emprestado),
 *   quantidade de 1 a QUANTIDADE_MAXIMA_ITEM e posição de 0 a n.
 * Memória: aloca o nó ItemCarrinho com malloc; o carrinho passa a ser dono.
 * Retorno: RES_OK; RES_INVALIDO (produto NULL, quantidade ou posição fora
 *   do intervalo, total estoura int); RES_DUPLICADO (o produto já está no
 *   carrinho: cada produto ocupa uma só posição; para somar, use
 *   carrinho_adicionar); RES_SEM_ESTOQUE; RES_SEM_MEMORIA.
 * Em qualquer falha o carrinho fica exatamente como estava. Custo O(n). */
Resultado carrinho_inserir_em(Carrinho *carrinho, Produto *produto,
                              int quantidade, int posicao);

/* Remove o item da posição "posicao" (0 a n-1) e libera o nó com free.
 * O produto apontado continua no estoque. Custo O(n).
 * Parâmetros: carrinho e posição (0 a n-1).
 * Retorno: RES_OK ou RES_INVALIDO (posição fora do intervalo). */
Resultado carrinho_remover_em(Carrinho *carrinho, int posicao);

/* Verifica se algum item aponta para "produto" (compara ENDEREÇOS, não
 * código). Usado antes de remover do estoque para evitar dangling pointer.
 * Parâmetros: carrinho e produto. Retorno: 1 se contém, 0 se não. Custo O(n). */
int carrinho_contem(const Carrinho *carrinho, const Produto *produto);

/* Verifica se o carrinho não tem itens. Custo O(1).
 * Parâmetro: carrinho. Retorno: 1 se vazio, 0 se há pelo menos um item. */
int carrinho_vazio(const Carrinho *carrinho);

/* Soma preco_centavos * quantidade de todos os itens, usando o preço atual
 * no estoque. Satura em INT_MAX se uma edição de preço exceder int. Custo O(n).
 * Parâmetro: carrinho. Retorno: total em centavos (>= 0). */
int carrinho_total_centavos(const Carrinho *carrinho);

/* Soma o campo quantidade de todos os itens do carrinho. Custo O(n).
 * Parâmetro: carrinho. Retorno: total de unidades (>= 0). */
int carrinho_total_unidades(const Carrinho *carrinho);

/* Libera todos os nós ItemCarrinho com free (cancelar compra ou após
 * pagamento) sem tocar nos produtos do estoque, e encerra o chamado de
 * atendente. Parâmetro: carrinho. Sem retorno. Custo O(n). */
void carrinho_esvaziar(Carrinho *carrinho);

/* Verifica se há item +18 ainda não liberado (bloqueia o pagamento). Custo O(n).
 * Parâmetro: carrinho. Retorno: 1 se há pendência, 0 caso contrário. */
int carrinho_pendente_atendente(const Carrinho *carrinho);

/* Abre (ou troca o motivo do) chamado de atendente. Custo O(1).
 * Parâmetros: carrinho e motivo (CHAMADO_AJUDA ou CHAMADO_IDADE).
 * Retorno: RES_OK ou RES_INVALIDO (CHAMADO_NENHUM ou valor fora do enum).
 * Não mexe nos itens, por isso é permitido com pagamento pendente. */
Resultado carrinho_chamar_atendente(Carrinho *carrinho, ChamadoAtendente motivo);

/* O atendente libera TODOS os itens +18 atuais e encerra o chamado.
 * Funciona mesmo sem chamado aberto. Custo O(n).
 * Parâmetro: carrinho. Retorno: unidades +18 liberadas agora (0 se nada). */
int carrinho_liberar_atendente(Carrinho *carrinho);

/* Converte texto em motivo: "ajuda" -> CHAMADO_AJUDA, "idade" -> CHAMADO_IDADE.
 * Parâmetros: texto (não NULL) e motivo (saída, não NULL).
 * Retorno: RES_OK ou RES_INVALIDO (neste caso *motivo não muda). */
Resultado chamado_de_texto(const char *texto, ChamadoAtendente *motivo);

/* Texto literal estático do motivo para JSON ("ajuda"/"idade"), ou NULL
 * para CHAMADO_NENHUM/desconhecido. Não liberar o ponteiro devolvido. */
const char *chamado_texto(ChamadoAtendente motivo);

#endif /* CARRINHO_H */
