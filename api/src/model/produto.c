/* produto.c — regras dos produtos e lista ordenada que possui seus nós.
 * Só a lista libera produtos inseridos; carrinhos apenas os referenciam. */
#include <stdlib.h>
#include <string.h>
#include "produto.h"

/* Calcula o dígito verificador de EAN-8/EAN-13 sobre os "n" primeiros dígitos.
 *
 * Passo a passo para o estudante:
 *   1) Andamos do dígito mais à DIREITA para o da esquerda.
 *   2) O da direita pesa 3, o próximo pesa 1, depois 3, e assim por diante.
 *   3) Somamos dígito x peso. Depois, dv = (10 - soma % 10) % 10.
 * Exemplo: corpo 789490001151 dá soma 73 e dv 7 (conta completa no .h).
 * Use "n" = tamanho do corpo, sem o dígito verificador. */
int ean_digito_verificador(const char *digitos, size_t n)
{
    int soma = 0;
    for (size_t i = 0; i < n; ++i) {
        size_t posicao_direita = n - 1 - i; /* 0 = último dígito do corpo */
        int peso = (posicao_direita % 2 == 0) ? 3 : 1;
        soma += (digitos[i] - '0') * peso;
    }
    return (10 - soma % 10) % 10;
}

/* Confere o código de barras (ver produto.h para a regra completa).
 * Códigos com 8 ou 13 dígitos são EAN e precisam de DV certo. Os demais
 * (letras, outros tamanhos, 12 ou 14 dígitos) são códigos internos e passam.
 * Escolha didática: 12 e 14 dígitos não são EAN válidos, então viram
 * código interno em vez de erro. */
Resultado codigo_conferir_ean(const char *codigo)
{
    if (codigo == NULL) return RES_INVALIDO;
    size_t n = strlen(codigo);
    if (n != 8 && n != 13) return RES_OK; /* tamanho não é de EAN: interno */
    for (size_t i = 0; i < n; ++i) {
        if (codigo[i] < '0' || codigo[i] > '9') return RES_OK; /* tem letra: interno */
    }
    int dv_certo = ean_digito_verificador(codigo, n - 1);
    return dv_certo == codigo[n - 1] - '0' ? RES_OK : RES_EAN_INVALIDO;
}

/* Confere campos recebidos. Devolve RES_INVALIDO se violarem os limites ou
 * RES_EAN_INVALIDO se o código for EAN com dígito verificador errado. */
Resultado produto_validar(const char *codigo, const char *nome,
                          int preco_centavos, int quantidade, int estoque_minimo)
{
    if (codigo == NULL || nome == NULL || codigo[0] == '\0' || nome[0] == '\0' ||
        strlen(codigo) >= TAM_CODIGO || strlen(nome) >= TAM_NOME ||
        preco_centavos <= 0 || preco_centavos > PRECO_MAXIMO ||
        quantidade < 0 || quantidade > QUANTIDADE_MAXIMA ||
        estoque_minimo < 0 || estoque_minimo > QUANTIDADE_MAXIMA ||
        strpbrk(nome, ";\n\r") != NULL) {
        return RES_INVALIDO;
    }
    for (const char *letra = codigo; *letra != '\0'; ++letra) {
        /* Testes ASCII explícitos não dependem do idioma do sistema. */
        if (!((*letra >= 'A' && *letra <= 'Z') ||
              (*letra >= 'a' && *letra <= 'z') ||
              (*letra >= '0' && *letra <= '9'))) {
            return RES_INVALIDO;
        }
    }
    return codigo_conferir_ean(codigo); /* EAN com DV errado vira RES_EAN_INVALIDO */
}

/* Recebe campos já validados; devolve novo nó ou NULL se malloc falhar. */
Produto *produto_criar(const char *codigo, const char *nome,
                       int preco_centavos, int quantidade, int estoque_minimo)
{
    Produto *novo = malloc(sizeof *novo);
    if (novo == NULL) {
        return NULL;
    }
    strcpy(novo->codigo, codigo);
    strcpy(novo->nome, nome);
    novo->preco_centavos = preco_centavos;
    novo->quantidade = quantidade;
    novo->estoque_minimo = estoque_minimo;
    novo->custo_centavos = 0; /* sem custo informado: não inventamos o valor. */
    novo->restrito_idade = 0; /* livre até alguém marcar como +18. */
    novo->proximo = NULL; /* O nó ainda não pertence a nenhuma lista. */
    return novo;
}

/* Atualiza campos editáveis do produto; retorna a validação, sem edição parcial. */
Resultado produto_atualizar(Produto *produto, const char *nome,
                            int preco_centavos, int estoque_minimo)
{
    if (produto == NULL || produto_validar(produto->codigo, nome, preco_centavos,
                                         produto->quantidade, estoque_minimo) != RES_OK) {
        return RES_INVALIDO;
    }
    /* memmove também permite que nome seja o próprio campo do produto. */
    memmove(produto->nome, nome, strlen(nome) + 1);
    produto->preco_centavos = preco_centavos;
    produto->estoque_minimo = estoque_minimo;
    return RES_OK;
}

/* Confere um custo: 0 (não informado) ou de 1 até PRECO_MAXIMO. Negativo ou
 * acima do limite é inválido. Devolve RES_OK ou RES_INVALIDO. */
Resultado produto_validar_custo(int custo_centavos)
{
    if (custo_centavos < 0 || custo_centavos > PRECO_MAXIMO) {
        return RES_INVALIDO;
    }
    return RES_OK;
}

/* Grava o custo de compra no produto depois de conferir a faixa. */
Resultado produto_definir_custo(Produto *produto, int custo_centavos)
{
    if (produto == NULL || produto_validar_custo(custo_centavos) != RES_OK) {
        return RES_INVALIDO;
    }
    produto->custo_centavos = custo_centavos;
    return RES_OK;
}

/* Marca o produto recebido como +18 (1) ou livre (0).
 * Parâmetros: o produto (nó do estoque) e o valor 0 ou 1.
 * Retorno: RES_OK, ou RES_INVALIDO sem alterar nada se o valor não for 0/1. */
Resultado produto_definir_restrito_idade(Produto *produto, int restrito_idade)
{
    if (produto == NULL || (restrito_idade != 0 && restrito_idade != 1)) {
        return RES_INVALIDO;
    }
    produto->restrito_idade = restrito_idade;
    return RES_OK;
}

/* Calcula o custo médio depois de uma entrada. Função PURA: não toca em nada,
 * só recebe números e devolve o novo custo. Por isso é fácil de testar.
 *
 * Por que long long? quantidade (até 100 mil) x custo (até 1 milhão) passa
 * de 2 bilhões, o limite do int. Usar long long evita estouro.
 *
 * Arredondamento "metade para cima": somamos metade do divisor antes de
 * dividir. Com total 201 e divisor 2: (201 + 1) / 2 = 101 (100,5 vira 101).
 * Para números positivos, isso é o mesmo que arredondar ao centavo mais próximo. */
int custo_medio_ponderado(int quantidade_anterior, int custo_anterior,
                          int quantidade_entrada, int custo_entrada)
{
    if (quantidade_entrada <= 0 || custo_entrada <= 0) {
        return custo_anterior; /* entrada sem custo informado: média não muda */
    }
    if (quantidade_anterior <= 0 || custo_anterior <= 0) {
        return custo_entrada;  /* nada antes, ou custo anterior não informado */
    }
    long long total = (long long)quantidade_anterior * custo_anterior
                    + (long long)quantidade_entrada * custo_entrada;
    long long divisor = (long long)quantidade_anterior + quantidade_entrada;
    return (int)((total + divisor / 2) / divisor);
}

/* Soma unidades positivas ao produto; retorna RES_INVALIDO acima do limite. */
Resultado produto_entrada(Produto *produto, int quantidade)
{
    /* Comparar com a diferença evita estourar int antes da validação. */
    if (produto == NULL || quantidade <= 0 ||
        quantidade > QUANTIDADE_MAXIMA - produto->quantidade) {
        return RES_INVALIDO;
    }
    produto->quantidade += quantidade;
    return RES_OK;
}

/* Entrada com custo: guarda a quantidade anterior ANTES de somar, porque o
 * custo médio usa o estoque que existia antes da chegada da mercadoria.
 * Se produto_entrada recusar, nada muda (nem o custo). */
Resultado produto_entrada_com_custo(Produto *produto, int quantidade, int custo_entrada)
{
    if (produto == NULL || produto_validar_custo(custo_entrada) != RES_OK) {
        return RES_INVALIDO;
    }
    int quantidade_anterior = produto->quantidade;
    Resultado resultado = produto_entrada(produto, quantidade);
    if (resultado != RES_OK) {
        return resultado;
    }
    produto->custo_centavos = custo_medio_ponderado(quantidade_anterior,
                                                    produto->custo_centavos,
                                                    quantidade, custo_entrada);
    return RES_OK;
}

/* Subtrai unidades positivas; retorna RES_SEM_ESTOQUE sem modificar em falha. */
Resultado produto_saida(Produto *produto, int quantidade)
{
    if (produto == NULL || quantidade <= 0) {
        return RES_INVALIDO;
    }
    if (quantidade > produto->quantidade) {
        return RES_SEM_ESTOQUE;
    }
    produto->quantidade -= quantidade;
    return RES_OK;
}

/* Recebe um produto; devolve 1 quando sua quantidade atingiu o mínimo. */
int produto_estoque_baixo(const Produto *produto)
{
    return produto->quantidade <= produto->estoque_minimo;
}

/* Aceita qualquer produto; parâmetros ignorados, retorno sempre 1. */
int filtro_todos(const Produto *produto, const void *contexto)
{
    (void)produto;
    (void)contexto;
    return 1;
}

/* Recebe um byte; retorna a letra minúscula somente para maiúsculas ASCII. */
static unsigned char minuscula_ascii(unsigned char letra)
{
    return letra >= 'A' && letra <= 'Z' ? (unsigned char)(letra + ('a' - 'A')) : letra;
}

/* Procura trecho em texto, sem distinguir caixa ASCII; devolve 1 se encontrar. */
static int contem_ascii(const char *texto, const char *trecho)
{
    if (*trecho == '\0') {
        return 1;
    }
    for (; *texto != '\0'; ++texto) {
        const char *atual = texto; /* Compara a partir de cada posição do texto. */
        const char *busca = trecho;
        while (*atual != '\0' && *busca != '\0' &&
               minuscula_ascii((unsigned char)*atual) == minuscula_ascii((unsigned char)*busca)) {
            ++atual;
            ++busca;
        }
        if (*busca == '\0') {
            return 1;
        }
    }
    return 0;
}

/* Recebe produto e texto opcional; retorna 1 se nome ou código contiver a busca. */
int filtro_busca(const Produto *produto, const void *texto_busca)
{
    const char *busca = texto_busca;
    return busca == NULL || contem_ascii(produto->nome, busca) ||
           contem_ascii(produto->codigo, busca);
}

/* Filtra produto pelo mínimo; contexto não é usado, retorno é 0 ou 1. */
int filtro_estoque_baixo(const Produto *produto, const void *contexto)
{
    (void)contexto;
    return produto_estoque_baixo(produto);
}

/* Inicializa estoque recebido como lista vazia; não retorna valor. */
void estoque_iniciar(Estoque *estoque)
{
    estoque->inicio = NULL; /* Ainda não há primeiro nó. */
    estoque->tamanho = 0;
}

/* Insere novo nó por código; retorna duplicado sem tomar posse do nó recusado. */
Resultado estoque_inserir(Estoque *estoque, Produto *novo)
{
    if (estoque == NULL || novo == NULL) {
        return RES_INVALIDO;
    }
    Produto *anterior = NULL; /* Guarda quem deverá apontar para novo. */
    Produto *atual = estoque->inicio;
    while (atual != NULL && strcmp(atual->codigo, novo->codigo) < 0) {
        anterior = atual;
        atual = atual->proximo; /* Avança sem perder o nó anterior. */
    }
    if (atual != NULL && strcmp(atual->codigo, novo->codigo) == 0) {
        return RES_DUPLICADO;
    }
    novo->proximo = atual; /* O novo nó aponta para seu sucessor. */
    if (anterior == NULL) {
        estoque->inicio = novo; /* Inserção antes do primeiro nó. */
    } else {
        anterior->proximo = novo; /* Reconecta o predecessor ao novo nó. */
    }
    ++estoque->tamanho;
    return RES_OK;
}

/* Busca código no estoque ordenado; retorna endereço existente ou NULL. */
Produto *estoque_buscar(const Estoque *estoque, const char *codigo)
{
    for (Produto *atual = estoque->inicio; atual != NULL; atual = atual->proximo) {
        int comparacao = strcmp(atual->codigo, codigo);
        if (comparacao == 0) {
            return atual;
        }
        if (comparacao > 0) {
            break; /* A ordem garante que não aparecerá mais adiante. */
        }
    }
    return NULL;
}

/* Desliga e libera o nó do código recebido; retorna não encontrado se ausente. */
Resultado estoque_remover(Estoque *estoque, const char *codigo)
{
    /* Produto ** aponta para o elo que guarda um Produto *: primeiro inicio,
     * depois proximo de cada nó. Assim a mesma atribuição remove no início
     * ou no meio, sem precisar de um caso especial para a cabeça da lista. */
    Produto **elo = &estoque->inicio;
    while (*elo != NULL && strcmp((*elo)->codigo, codigo) < 0) {
        elo = &(*elo)->proximo; /* Agora editamos o elo do próximo nó. */
    }
    if (*elo == NULL || strcmp((*elo)->codigo, codigo) != 0) {
        return RES_NAO_ENCONTRADO;
    }
    Produto *removido = *elo; /* Guarda o endereço antes de desligá-lo. */
    *elo = removido->proximo; /* O elo passa a pular o nó removido. */
    free(removido);
    --estoque->tamanho;
    return RES_OK;
}

/* Soma preço vezes quantidade do estoque; retorna centavos em long long. */
long long estoque_valor_total(const Estoque *estoque)
{
    long long total = 0;
    for (const Produto *atual = estoque->inicio; atual != NULL; atual = atual->proximo) {
        total += (long long)atual->preco_centavos * atual->quantidade;
    }
    return total;
}

/* Soma CUSTO x quantidade só dos produtos com custo informado. Produtos sem
 * custo (0) são pulados: somar 0 seria esconder que falta informação. */
long long estoque_valor_custo(const Estoque *estoque)
{
    long long total = 0;
    for (const Produto *atual = estoque->inicio; atual != NULL; atual = atual->proximo) {
        if (atual->custo_centavos > 0) {
            total += (long long)atual->custo_centavos * atual->quantidade;
        }
    }
    return total;
}

/* Conta produtos sem custo informado (custo_centavos == 0). */
int estoque_contar_sem_custo(const Estoque *estoque)
{
    int quantidade = 0;
    for (const Produto *atual = estoque->inicio; atual != NULL; atual = atual->proximo) {
        if (atual->custo_centavos == 0) {
            ++quantidade;
        }
    }
    return quantidade;
}

/* Conta nós em alerta no estoque recebido; devolve a contagem. */
int estoque_contar_baixo(const Estoque *estoque)
{
    int quantidade = 0;
    for (const Produto *atual = estoque->inicio; atual != NULL; atual = atual->proximo) {
        quantidade += produto_estoque_baixo(atual);
    }
    return quantidade;
}

/* Libera todos os nós do estoque recebido e o reinicializa; sem retorno. */
void estoque_liberar(Estoque *estoque)
{
    Produto *atual = estoque->inicio;
    while (atual != NULL) {
        Produto *proximo = atual->proximo; /* Salva antes de liberar atual. */
        free(atual);
        atual = proximo;
    }
    estoque_iniciar(estoque);
}
