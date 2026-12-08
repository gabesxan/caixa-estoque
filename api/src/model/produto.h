/*
 * produto.h — MODEL do estoque.
 *
 * Estrutura de dados: LISTA SIMPLESMENTE ENCADEADA, ORDENADA pelo código.
 *
 *   Estoque.inicio -> [7891|Água] -> [7892|Café] -> [7893|Pão] -> NULL
 *
 * Cada nó (Produto) é criado com malloc e guarda um ponteiro para o
 * próximo nó. A lista é dona dos nós: só estoque_remover e
 * estoque_liberar chamam free.
 *
 * Dinheiro é guardado em CENTAVOS (int) para evitar erro de arredondamento
 * de float: R$ 4,99 vira 499.
 */
#ifndef PRODUTO_H
#define PRODUTO_H

#include <stddef.h>
#include "resultado.h"

#define TAM_CODIGO 32        /* 31 caracteres + '\0'                     */
#define TAM_NOME 64          /* 63 caracteres + '\0'                     */
#define PRECO_MAXIMO 1000000 /* R$ 10.000,00 em centavos                 */
#define QUANTIDADE_MAXIMA 100000

/* PREÇO x CUSTO (para o estudante):
 *   preco_centavos é o que o CLIENTE paga no caixa.
 *   custo_centavos é o que a LOJA pagou pela mercadoria (custo médio de compra).
 *   A diferença entre os dois é a margem de lucro. O valor do estoque a preço
 *   de venda (valor_estoque_centavos) e a preço de custo
 *   (valor_estoque_custo_centavos) são coisas diferentes. */
typedef struct Produto {
    char codigo[TAM_CODIGO];   /* código de barras ou SKU: só letras/dígitos */
    char nome[TAM_NOME];       /* nome exibido; não pode ter ';' nem '\n'     */
    int preco_centavos;        /* preço de VENDA unitário em centavos (> 0)  */
    int quantidade;            /* unidades em estoque (>= 0)                 */
    int estoque_minimo;        /* abaixo ou igual a isso => alerta           */
    int custo_centavos;        /* custo médio de COMPRA em centavos; 0 = não
                                * informado (não inventamos esse valor)       */
    int restrito_idade;        /* 1 = venda só para maiores de 18 anos (+18);
                                * 0 = livre. É dado do PRODUTO; a liberação
                                * de cada compra fica no ItemCarrinho.         */
    struct Produto *proximo;   /* próximo nó da lista, ou NULL no fim        */
} Produto;

typedef struct {
    Produto *inicio;           /* primeiro nó (menor código), NULL se vazia  */
    int tamanho;               /* quantos produtos existem na lista          */
} Estoque;

/* Ponteiro para função usado para filtrar produtos (busca, estoque baixo).
 * "contexto" leva um dado extra, por exemplo o texto da busca. */
typedef int (*FiltroProduto)(const Produto *produto, const void *contexto);

/* ---- Regras de um produto ---------------------------------------- */

/* Dígito verificador de EAN-8 ou EAN-13, calculado sobre os "n" dígitos do
 * corpo (sem o último). Devolve de 0 a 9.
 *
 * Exemplo calculado à mão com 7894900011517 (Coca-Cola 2 L):
 *   corpo = 789490001151 (12 dígitos). Da direita para a esquerda os pesos
 *   são 3, 1, 3, 1... (é o mesmo que 1, 3, 1, 3... da esquerda no EAN-13).
 *   7x1 + 8x3 + 9x1 + 4x3 + 9x1 + 0x3 + 0x1 + 0x3 + 1x1 + 1x3 + 5x1 + 1x3
 *   = 7 + 24 + 9 + 12 + 9 + 0 + 0 + 0 + 1 + 3 + 5 + 3 = 73
 *   dv = (10 - 73 % 10) % 10 = (10 - 3) % 10 = 7  → bate com o último dígito. */
int ean_digito_verificador(const char *digitos, size_t n);

/* Confere o código de barras da loja.
 *   - Só dígitos com 8 ou 13 caracteres: é EAN, e o dígito verificador TEM de bater.
 *   - Qualquer outro código (letras, outro tamanho, 12 ou 14 dígitos) é código
 *     interno da loja e é aceito como hoje.
 * Devolve RES_OK ou RES_EAN_INVALIDO. */
Resultado codigo_conferir_ean(const char *codigo);

/* Confere as regras dos campos. Devolve RES_OK, RES_INVALIDO ou RES_EAN_INVALIDO. */
Resultado produto_validar(const char *codigo, const char *nome,
                          int preco_centavos, int quantidade,
                          int estoque_minimo);

/* Aloca um novo nó com malloc. Devolve NULL se faltar memória.
 * Não valida: chame produto_validar antes. */
Produto *produto_criar(const char *codigo, const char *nome,
                       int preco_centavos, int quantidade,
                       int estoque_minimo);

/* Altera nome, preço e mínimo (o código e a quantidade não mudam aqui). */
Resultado produto_atualizar(Produto *produto, const char *nome,
                            int preco_centavos, int estoque_minimo);

/* Confere um custo: 0 (não informado) ou de 1 até PRECO_MAXIMO.
 * Devolve RES_OK ou RES_INVALIDO. */
Resultado produto_validar_custo(int custo_centavos);

/* Define o custo de compra do produto (usado no cadastro e na edição). */
Resultado produto_definir_custo(Produto *produto, int custo_centavos);

/* Marca (1) ou desmarca (0) o produto como +18. Qualquer outro valor é
 * RES_INVALIDO e o produto não muda. Devolve RES_OK ou RES_INVALIDO. */
Resultado produto_definir_restrito_idade(Produto *produto, int restrito_idade);

/* Entrada de mercadoria: soma "quantidade" (> 0) ao estoque.
 * O custo NÃO muda aqui: é a função de entrada sem informação de custo. */
Resultado produto_entrada(Produto *produto, int quantidade);

/* Entrada COM custo da compra. Soma a quantidade e recalcula o custo médio
 * com custo_medio_ponderado. "custo_entrada" = 0 significa "não informado":
 * nesse caso o custo médio fica como estava. */
Resultado produto_entrada_com_custo(Produto *produto, int quantidade, int custo_entrada);

/* Custo médio ponderado móvel depois de uma entrada.
 *   novo = (qtd_anterior * custo_anterior + qtd_entrada * custo_entrada)
 *          / (qtd_anterior + qtd_entrada)
 * Arredondado para o centavo mais próximo (metade para cima).
 * Exemplos à mão:
 *   3 un. a 1000 + 2 un. a 1501: (3000 + 3002) / 5 = 1200,4 -> 1200
 *   1 un. a 100  + 1 un. a 101 : (100 + 101) / 2   = 100,5  -> 101
 * Regras: se "custo_entrada" é 0 (não informado), o custo anterior é mantido;
 * se "custo_anterior" é 0 (não informado), o custo novo é o da entrada. */
int custo_medio_ponderado(int quantidade_anterior, int custo_anterior,
                          int quantidade_entrada, int custo_entrada);

/* Saída (venda, perda, avaria): subtrai "quantidade" (> 0).
 * Devolve RES_SEM_ESTOQUE se não houver unidades suficientes. */
Resultado produto_saida(Produto *produto, int quantidade);

/* 1 se a quantidade está menor ou igual ao estoque mínimo. */
int produto_estoque_baixo(const Produto *produto);

/* Filtros prontos para usar como FiltroProduto. */
int filtro_todos(const Produto *produto, const void *contexto);
int filtro_busca(const Produto *produto, const void *texto_busca);
int filtro_estoque_baixo(const Produto *produto, const void *contexto);

/* ---- Operações da lista ------------------------------------------ */

void estoque_iniciar(Estoque *estoque);

/* Insere mantendo a ordem por código. RES_DUPLICADO se o código existe
 * (nesse caso o nó NÃO é inserido e quem chamou continua dono dele). */
Resultado estoque_inserir(Estoque *estoque, Produto *novo);

/* Busca linear; para cedo porque a lista é ordenada. NULL se não achar. */
Produto *estoque_buscar(const Estoque *estoque, const char *codigo);

/* Desliga o nó da lista e libera a memória dele. */
Resultado estoque_remover(Estoque *estoque, const char *codigo);

/* Soma de PREÇO DE VENDA x quantidade de todos os produtos, em centavos. */
long long estoque_valor_total(const Estoque *estoque);

/* Soma de CUSTO x quantidade, só dos produtos com custo informado (custo > 0).
 * Produtos sem custo não entram: não inventamos o valor. */
long long estoque_valor_custo(const Estoque *estoque);

/* Quantos produtos estão sem custo informado (custo_centavos == 0). */
int estoque_contar_sem_custo(const Estoque *estoque);

/* Conta produtos com estoque baixo. */
int estoque_contar_baixo(const Estoque *estoque);

/* Libera todos os nós e deixa a lista vazia. */
void estoque_liberar(Estoque *estoque);

#endif /* PRODUTO_H */
