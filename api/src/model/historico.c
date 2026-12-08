/* historico.c — MODEL: recupera históricos e grava pendências em append.
 * V/I/F delimitam uma venda completa; linha parcial e bloco sem F são ignorados.
 * Ids monotônicos permitem ignorar repetição se uma gravação de resultado
 * incerto for tentada novamente. fflush não equivale a uma transação nem fsync. */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"

/* Recebe texto decimal e limites; devolve 1 e preenche saída somente se válido.
 * Um '-' inicial só é aceito quando o mínimo é negativo (diferença do inventário). */
static int numero(const char *texto, long long minimo, long long maximo, long long *saida)
{
    const char *digitos = texto[0] == '-' && minimo < 0 ? texto + 1 : texto;
    if (*digitos == '\0') return 0;
    for (const char *p = digitos; *p; ++p) if (*p < '0' || *p > '9') return 0;
    char *fim;
    errno = 0;
    long long valor = strtoll(texto, &fim, 10);
    if (errno == ERANGE || *fim || valor < minimo || valor > maximo) return 0;
    *saida = valor;
    return 1;
}

/* Divide linha mutável em até capacidade campos; devolve contagem ou 0 em excesso. */
static int campos(char *linha, char **saida, int capacidade)
{
    int n = 1;
    saida[0] = linha;
    for (char *p = linha; *p; ++p) {
        if (*p == ';') {
            if (n == capacidade) return 0;
            *p = '\0';
            saida[n++] = p + 1; /* Guarda endereço do campo, sem outra alocação. */
        }
    }
    return n;
}

/* Lê linha completa; retorna 1, 0 no fim ou -1 para longa/parcial, descartando resto. */
static int ler_linha(FILE *arquivo, char linha[512])
{
    /* O descarte de uma cauda parcial pode já ter atingido EOF/erro.
     * Em erro de I/O, não tentamos continuar a partir de posição indeterminada. */
    if (feof(arquivo) || ferror(arquivo)) return 0;
    if (fgets(linha, 512, arquivo) == NULL) return 0;
    size_t n = strlen(linha);
    if (n == 0 || linha[n - 1] != '\n') {
        int letra;
        while ((letra = fgetc(arquivo)) != '\n' && letra != EOF) { }
        return -1;
    }
    linha[--n] = '\0';
    if (n > 0 && linha[n - 1] == '\r') linha[n - 1] = '\0';
    return 1;
}

/* Libera venda em construção (ainda fora da pilha); aceita NULL e não retorna valor. */
static void descartar_venda(Venda *venda)
{
    if (venda != NULL) { free(venda->itens); free(venda); }
}

/* Interpreta cabeçalho V em campos já separados; devolve nó ou NULL para inválido/OOM. */
static Venda *cabecalho_venda(char **c, int n, Resultado *resultado)
{
    long long id, data, total, recebido, troco, itens;
    FormaPagamento forma;
    *resultado = RES_INVALIDO;
    if (n != 8 || !numero(c[1], 1, INT_MAX - 1, &id) ||
        !numero(c[2], 0, LLONG_MAX, &data) || (long long)(time_t)data != data ||
        forma_pagamento_de_texto(c[3], &forma) != RES_OK ||
        !numero(c[4], 1, INT_MAX, &total) || !numero(c[5], total, INT_MAX, &recebido) ||
        !numero(c[6], 0, INT_MAX, &troco) || troco != recebido - total ||
        (forma != PAGAMENTO_DINHEIRO && troco != 0) ||
        !numero(c[7], 1, QUANTIDADE_MAXIMA, &itens)) return NULL;
    Venda *venda = calloc(1, sizeof *venda);
    if (venda == NULL) { *resultado = RES_SEM_MEMORIA; return NULL; }
    venda->itens = calloc((size_t)itens, sizeof *venda->itens);
    if (venda->itens == NULL) { free(venda); *resultado = RES_SEM_MEMORIA; return NULL; }
    venda->id = (int)id;
    venda->data = (time_t)data;
    venda->forma = forma;
    venda->total_centavos = (int)total;
    venda->recebido_centavos = (int)recebido;
    venda->troco_centavos = (int)troco;
    venda->qtd_itens = (int)itens;
    *resultado = RES_OK;
    return venda;
}

/* Confere textos de uma cópia histórica; aceita SKU antigo, sem revalidar EAN atual. */
static int textos_validos(const char *codigo, const char *nome)
{
    return *codigo && strlen(codigo) < TAM_CODIGO && *nome && strlen(nome) < TAM_NOME &&
           strpbrk(codigo, "\r\n") == NULL && strpbrk(nome, "\r\n") == NULL;
}

/* Interpreta I no endereço de item recebido; retorna 1 válido, 0 inválido. */
static int carregar_item(char **c, int n, ItemVenda *item)
{
    long long preco, quantidade;
    if (n != 5 || !textos_validos(c[1], c[2]) ||
        !numero(c[3], 1, PRECO_MAXIMO, &preco) ||
        !numero(c[4], 1, QUANTIDADE_MAXIMA_ITEM, &quantidade)) return 0;
    strcpy(item->codigo, c[1]);
    strcpy(item->nome, c[2]);
    item->preco_centavos = (int)preco;
    item->quantidade = (int)quantidade;
    return 1;
}

/* Carrega blocos completos em ordem crescente; retorna erro de I/O/memória ou OK. */
static Resultado carregar_vendas(Historico *historico, PilhaVendas *pilha)
{
    FILE *arquivo = fopen(historico->arquivo_vendas, "r");
    if (arquivo == NULL) return errno == ENOENT ? RES_OK : RES_ERRO_ARQUIVO;
    Venda *atual = NULL;
    int lidos = 0, leitura;
    long long soma = 0;
    char linha[512];
    Resultado resultado = RES_OK;
    while ((leitura = ler_linha(arquivo, linha)) != 0) {
        char *c[8];
        int n = leitura > 0 ? campos(linha, c, 8) : 0;
        if (n == 1 && linha[0] == '\0') continue;
        if (n > 0 && strcmp(c[0], "V") == 0) {
            descartar_venda(atual); /* Novo V também encerra um bloco incompleto. */
            atual = cabecalho_venda(c, n, &resultado);
            if (resultado == RES_SEM_MEMORIA) break;
            resultado = RES_OK;
            lidos = 0;
            soma = 0;
            if (atual != NULL && atual->id <= historico->ultima_venda_gravada) {
                descartar_venda(atual); atual = NULL; /* Repetição de append incerto. */
            }
        } else if (atual != NULL && n > 0 && strcmp(c[0], "I") == 0 &&
                   lidos < atual->qtd_itens && carregar_item(c, n, &atual->itens[lidos])) {
            soma += (long long)atual->itens[lidos].preco_centavos * atual->itens[lidos].quantidade;
            ++lidos;
        } else if (atual != NULL && n == 2 && strcmp(c[0], "F") == 0) {
            long long id;
            if (numero(c[1], atual->id, atual->id, &id) && lidos == atual->qtd_itens && soma == atual->total_centavos) {
                pilha_empilhar(pilha, atual); /* Mais recente vai para o topo. */
                historico->ultima_venda_gravada = atual->id;
                pilha->proximo_id = atual->id + 1;
                atual = NULL; /* A pilha assumiu a posse. */
            } else { descartar_venda(atual); atual = NULL; }
        } else {
            fprintf(stderr, "aviso: linha/bloco inválido no histórico de vendas\n");
            descartar_venda(atual); atual = NULL;
        }
    }
    descartar_venda(atual); /* Venda sem marcador F não entra na pilha. */
    if (ferror(arquivo)) resultado = RES_ERRO_ARQUIVO;
    if (fclose(arquivo) != 0) resultado = RES_ERRO_ARQUIVO;
    return resultado;
}

/* Completa o movimento com os campos da E1/E2 (c[7] a c[10] da linha nova):
 * motivo em texto ("" = nenhum), observação, saldo anterior e novo.
 * Devolve 1 se todos são válidos; 0 para recusar a linha. */
static int ler_detalhes(char **c, Movimento *movimento)
{
    long long anterior, novo;
    if (c[7][0] != '\0' && motivo_de_texto(c[7], &movimento->motivo) != RES_OK) return 0;
    if (observacao_validar(c[8]) != RES_OK) return 0;
    if (!numero(c[9], 0, QUANTIDADE_MAXIMA, &anterior) || !numero(c[10], 0, QUANTIDADE_MAXIMA, &novo)) return 0;
    strcpy(movimento->observacao, c[8]); /* cabe: observacao_validar conferiu o tamanho */
    movimento->saldo_anterior = (int)anterior;
    movimento->saldo_novo = (int)novo;
    return 1;
}

/* Lê eventos únicos e repõe só os últimos 50 na fila; retorna erro de I/O ou OK.
 * Formatos aceitos (o antigo continua válido; ausentes ficam nulos):
 *   C2:    M;id;tipo;data;quantidade;codigo;nome
 *   E1/E2: M;id;tipo;data;quantidade;codigo;nome;motivo;observacao;saldo_anterior;saldo_novo */
static Resultado carregar_movimentos(Historico *historico, FilaMovimentos *fila)
{
    FILE *arquivo = fopen(historico->arquivo_movimentos, "r");
    if (arquivo == NULL) return errno == ENOENT ? RES_OK : RES_ERRO_ARQUIVO;
    char linha[512];
    int leitura;
    while ((leitura = ler_linha(arquivo, linha)) != 0) {
        char *c[11];
        int n = leitura > 0 ? campos(linha, c, 11) : 0;
        long long id, tipo = -1, data, quantidade;
        if (n == 1 && !linha[0]) continue;
        /* Só o inventário tem quantidade negativa (diferença com sinal). */
        int valida = (n == 7 || n == 11) && strcmp(c[0], "M") == 0 &&
            numero(c[1], 1, LLONG_MAX - 1, &id) &&
            numero(c[2], MOV_CADASTRO, MOV_ULTIMO_TIPO, &tipo) &&
            numero(c[3], 0, LLONG_MAX, &data) && (long long)(time_t)data == data &&
            numero(c[4], tipo == MOV_INVENTARIO ? -QUANTIDADE_MAXIMA : 0,
                   tipo == MOV_INVENTARIO ? QUANTIDADE_MAXIMA : INT_MAX, &quantidade) &&
            strlen(c[5]) < TAM_CODIGO && strlen(c[6]) < TAM_NOME;
        Movimento movimento = movimento_criar(MOV_CADASTRO, NULL, 0, 0);
        if (valida && n == 11) valida = ler_detalhes(c, &movimento);
        if (!valida) {
            fprintf(stderr, "aviso: linha inválida no histórico de movimentos\n");
            continue;
        }
        if (id < historico->proximo_evento) continue; /* Não duplica a visão. */
        movimento.tipo = (TipoMovimento)tipo;
        movimento.quantidade = (int)quantidade;
        movimento.data = (time_t)data;
        strcpy(movimento.codigo, c[5]);
        strcpy(movimento.nome, c[6]);
        fila_adicionar(fila, &movimento);
        historico->proximo_evento = id + 1;
    }
    int ok = !ferror(arquivo);
    if (fclose(arquivo) != 0) ok = 0;
    return ok ? RES_OK : RES_ERRO_ARQUIVO;
}

/* Inicializa estado e caminhos recebidos; devolve INVALIDO se o caminho não couber. */
Resultado historico_iniciar(Historico *historico, const char *estoque, const char *vendas)
{
    memset(historico, 0, sizeof *historico);
    historico->proximo_evento = 1;
    int a = vendas == NULL ? snprintf(historico->arquivo_vendas, sizeof historico->arquivo_vendas, "%s.vendas.csv", estoque) :
                            snprintf(historico->arquivo_vendas, sizeof historico->arquivo_vendas, "%s", vendas);
    int b = snprintf(historico->arquivo_movimentos, sizeof historico->arquivo_movimentos, "%s.movimentos.csv", estoque);
    if (a <= 0 || b < 0 || (size_t)a >= sizeof historico->arquivo_vendas ||
        (size_t)b >= sizeof historico->arquivo_movimentos) return RES_INVALIDO;
    char temporario[TAM_CAMINHO_HISTORICO];
    int t = snprintf(temporario, sizeof temporario, "%s.tmp", estoque);
    if (t < 0 || (size_t)t >= sizeof temporario ||
        strcmp(historico->arquivo_vendas, estoque) == 0 ||
        strcmp(historico->arquivo_vendas, temporario) == 0 ||
        strcmp(historico->arquivo_vendas, historico->arquivo_movimentos) == 0) return RES_INVALIDO;
    return RES_OK;
}

/* Recebe estruturas vazias e carrega os dois arquivos independentes; devolve resultado. */
Resultado historico_carregar(Historico *historico, PilhaVendas *vendas, FilaMovimentos *movimentos)
{
    Resultado a = carregar_vendas(historico, vendas);
    Resultado b = carregar_movimentos(historico, movimentos);
    return a != RES_OK ? a : b;
}

/* Reserva n posições adicionais antes de alterar modelos; retorna erro sem perder vetor. */
Resultado historico_reservar(Historico *historico, size_t n)
{
    if (n > (size_t)(LLONG_MAX - historico->proximo_evento) ||
        n > SIZE_MAX / sizeof(Evento) - historico->quantidade) return RES_INVALIDO;
    size_t necessario = historico->quantidade + n;
    if (necessario <= historico->capacidade) return RES_OK;
    Evento *novo = realloc(historico->pendentes, necessario * sizeof *novo);
    if (novo == NULL) return RES_SEM_MEMORIA;
    historico->pendentes = novo; /* O endereço antigo pode ter mudado. */
    historico->capacidade = necessario;
    return RES_OK;
}

/* Copia movimento para espaço previamente reservado; atribui próximo id, sem retorno. */
void historico_registrar(Historico *historico, const Movimento *movimento)
{
    Evento *evento = &historico->pendentes[historico->quantidade++];
    evento->id = historico->proximo_evento++;
    evento->movimento = *movimento;
}

/* Descarrega stdio e fecha arquivo recebido; devolve 1 somente se as três checagens passam. */
static int concluir(FILE *arquivo, int ok)
{
    if (fflush(arquivo) != 0 || ferror(arquivo)) ok = 0;
    if (fclose(arquivo) != 0) ok = 0;
    return ok;
}

/* Anexa vendas ainda não confirmadas em ordem cronológica; devolve erro/OK.
 * Nova linha antes de V isola qualquer cauda incompleta deixada por falha anterior. */
Resultado historico_salvar_vendas(Historico *historico, const PilhaVendas *pilha)
{
    size_t n = 0;
    for (const Venda *v = pilha->topo; v != NULL && v->id > historico->ultima_venda_gravada; v = v->abaixo) ++n;
    if (n == 0) return RES_OK;
    if (n > SIZE_MAX / sizeof(const Venda *)) return RES_SEM_MEMORIA;
    /* Vetor temporário de ponteiros emprestados para gravar em ordem cronológica (mais antiga antes). */
    const Venda **ordem = malloc(n * sizeof *ordem);
    if (ordem == NULL) return RES_SEM_MEMORIA;
    const Venda *v = pilha->topo;
    for (size_t i = n; i > 0; --i) { ordem[i - 1] = v; v = v->abaixo; }
    FILE *arquivo = fopen(historico->arquivo_vendas, "a");
    if (arquivo == NULL) { free(ordem); return RES_ERRO_ARQUIVO; }
    int ok = 1;
    for (size_t i = 0; i < n; ++i) {
        v = ordem[i];
        if (fprintf(arquivo, "\nV;%d;%lld;%s;%d;%d;%d;%d\n", v->id, (long long)v->data,
                    forma_pagamento_texto(v->forma), v->total_centavos, v->recebido_centavos,
                    v->troco_centavos, v->qtd_itens) < 0) ok = 0;
        for (int j = 0; j < v->qtd_itens; ++j) {
            const ItemVenda *item = &v->itens[j];
            if (fprintf(arquivo, "I;%s;%s;%d;%d\n", item->codigo, item->nome,
                        item->preco_centavos, item->quantidade) < 0) ok = 0;
        }
        if (fprintf(arquivo, "F;%d\n", v->id) < 0) ok = 0;
    }
    if (concluir(arquivo, ok)) historico->ultima_venda_gravada = pilha->topo->id;
    else ok = 0;
    free(ordem);
    return ok ? RES_OK : RES_ERRO_ARQUIVO;
}

/* Anexa todos os eventos pendentes e só os limpa após confirmar escrita; devolve resultado. */
Resultado historico_salvar_movimentos(Historico *historico)
{
    if (historico->quantidade == 0) return RES_OK;
    FILE *arquivo = fopen(historico->arquivo_movimentos, "a");
    if (arquivo == NULL) return RES_ERRO_ARQUIVO;
    int ok = 1;
    for (size_t i = 0; i < historico->quantidade; ++i) {
        const Evento *evento = &historico->pendentes[i];
        const Movimento *m = &evento->movimento;
        const char *motivo = motivo_texto(m->motivo); /* NULL = sem motivo */
        if (fprintf(arquivo, "\nM;%lld;%d;%lld;%d;%s;%s;%s;%s;%d;%d\n", evento->id, m->tipo,
                    (long long)m->data, m->quantidade, m->codigo, m->nome,
                    motivo == NULL ? "" : motivo, m->observacao,
                    m->saldo_anterior, m->saldo_novo) < 0) ok = 0;
    }
    if (concluir(arquivo, ok)) historico->quantidade = 0;
    else ok = 0;
    return ok ? RES_OK : RES_ERRO_ARQUIVO;
}

/* Libera somente o vetor pertencente ao histórico; pilha e fila continuam dos chamadores. */
void historico_liberar(Historico *historico)
{
    free(historico->pendentes);
    historico->pendentes = NULL;
    historico->quantidade = historico->capacidade = 0;
}
