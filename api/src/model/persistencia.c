/*
 * persistencia.c — MODEL: lê e grava o estoque em arquivo CSV.
 *
 * Conceito para o estudante: ler um arquivo é "pegar um pedaço por vez".
 * Usamos fgets para ler uma LINHA por vez (num buffer de tamanho fixo),
 * depois quebramos a linha nos ';' para pegar os campos de um produto:
 * 7 campos no formato atual (com custo e restrito_idade), 6 em arquivos
 * da E3 (sem restrito_idade = 0) ou 5 nos mais antigos (custo = 0 também).
 *
 * Gravar com segurança: escrevemos num arquivo temporário (.tmp) e só
 * depois trocamos pelo arquivo original com rename. Assim, se o programa
 * cair no meio da gravação, o arquivo antigo continua inteiro.
 */
#include "persistencia.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAMANHO_LINHA 256    /* maior linha aceita, incluindo o '\n'      */
#define TOTAL_CAMPOS 7       /* codigo;nome;preco;quantidade;minimo;custo;restrito_idade
                              * (antigos: 6 campos sem restrito, 5 sem custo) */
#define TAMANHO_CAMINHO 4096 /* espaço para o nome do arquivo temporário  */

/* Quebra a linha nos ';' trocando cada ';' por '\0'. Guarda em "campos"
 * o endereço do início de cada pedaço. Devolve quantos campos achou,
 * ou -1 se a linha tiver mais do que "max" campos.
 *
 * Por que não strtok? strtok guarda estado escondido entre chamadas;
 * aqui o aluno vê cada passo: cada ';' vira '\0' e marca o próximo campo. */
static int dividir_linha(char *linha, char *campos[], int max)
{
    int quantidade = 0;
    campos[quantidade++] = linha; /* o primeiro campo começa no início */

    for (char *p = linha; *p != '\0'; ++p) {
        if (*p == ';') {
            if (quantidade >= max) {
                return -1; /* mais separadores do que campos esperados */
            }
            *p = '\0';                       /* fecha o campo anterior */
            campos[quantidade++] = p + 1;    /* o próximo começa depois do ';' */
        }
    }
    return quantidade;
}

/* Converte texto em int, checando tudo: dígitos, fim da string e faixa de int.
 * Devolve 0 se deu certo ou -1 se o texto não for um número válido. */
static int texto_para_int(const char *texto, int *saida)
{
    char *fim = NULL;
    errno = 0;
    long valor = strtol(texto, &fim, 10);

    if (fim == texto || *fim != '\0' || errno == ERANGE ||
        valor < INT_MIN || valor > INT_MAX) {
        return -1;
    }
    *saida = (int)valor;
    return 0;
}

/* Remove o '\n' e o '\r' do fim da linha lida (para Windows e Linux). */
static void remover_fim_de_linha(char *linha)
{
    size_t tamanho = strlen(linha);
    while (tamanho > 0 && (linha[tamanho - 1] == '\n' || linha[tamanho - 1] == '\r')) {
        linha[--tamanho] = '\0';
    }
}

/* Descarta o resto de uma linha maior que o buffer, até o próximo '\n'
 * ou o fim do arquivo. Assim a leitura volta a começar numa linha nova. */
static void descartar_resto_da_linha(FILE *arquivo)
{
    int caractere;
    do {
        caractere = fgetc(arquivo);
    } while (caractere != '\n' && caractere != EOF);
}

/* Lê uma linha de dados, valida e insere na lista. Devolve RES_OK se o
 * produto entrou, ou RES_INVALIDO / RES_DUPLICADO / RES_SEM_MEMORIA se não entrou.
 * Quem chama decide o aviso a mostrar, usando o número da linha. */
static Resultado inserir_linha(Estoque *estoque, char *linha)
{
    char *campos[TOTAL_CAMPOS];
    int achados = dividir_linha(linha, campos, TOTAL_CAMPOS);
    /* Aceitamos 7, 6 ou 5 campos. O que faltar no arquivo antigo vira 0:
     * custo 0 = "não informado" e restrito 0 = produto livre. Não inventamos. */
    if (achados < TOTAL_CAMPOS - 2) {
        return RES_INVALIDO;
    }

    int preco = 0;
    int quantidade = 0;
    int minimo = 0;
    int custo = 0;
    int restrito = 0;
    if (texto_para_int(campos[2], &preco) != 0 ||
        texto_para_int(campos[3], &quantidade) != 0 ||
        texto_para_int(campos[4], &minimo) != 0) {
        return RES_INVALIDO;
    }
    if (achados >= 6 && texto_para_int(campos[5], &custo) != 0) {
        return RES_INVALIDO;
    }
    /* Só "0" ou "1": produto_definir_restrito_idade recusa o resto logo abaixo. */
    if (achados == TOTAL_CAMPOS && texto_para_int(campos[6], &restrito) != 0) {
        return RES_INVALIDO;
    }

    /* Mesmas regras de sempre: o arquivo não pode burlar a validação. */
    if (produto_validar(campos[0], campos[1], preco, quantidade, minimo) != RES_OK ||
        produto_validar_custo(custo) != RES_OK) {
        return RES_INVALIDO;
    }

    Produto *novo = produto_criar(campos[0], campos[1], preco, quantidade, minimo);
    if (novo == NULL) {
        return RES_SEM_MEMORIA;
    }
    novo->custo_centavos = custo; /* produto_criar começa com custo 0 */
    if (produto_definir_restrito_idade(novo, restrito) != RES_OK) {
        free(novo); /* valor diferente de 0/1: a linha é recusada */
        return RES_INVALIDO;
    }

    Resultado resultado = estoque_inserir(estoque, novo);
    if (resultado != RES_OK) {
        /* Não entrou na lista, então ainda é nosso: liberamos aqui. */
        free(novo);
    }
    return resultado;
}

/* Lê o arquivo CSV e insere os produtos válidos na lista. Linhas inválidas
 * ou duplicadas são puladas com aviso em stderr. Devolve RES_ERRO_ARQUIVO
 * se o arquivo não puder ser aberto. */
Resultado persistencia_carregar(Estoque *estoque, const char *caminho)
{
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        return RES_ERRO_ARQUIVO;
    }

    char linha[TAMANHO_LINHA];
    int numero = 0;

    /* A primeira linha é o cabeçalho: lemos e ignoramos. Arquivo vazio não
     * tem produtos (OK); erro de leitura logo no início é RES_ERRO_ARQUIVO. */
    if (fgets(linha, sizeof linha, arquivo) == NULL) {
        int erro = ferror(arquivo);
        fclose(arquivo);
        return erro ? RES_ERRO_ARQUIVO : RES_OK;
    }
    numero = 1;

    /* Conferimos feof/ferror ANTES de cada fgets: depois do fim do arquivo
     * ou de um erro, a posição do arquivo não é confiável e não lemos mais. */
    while (!feof(arquivo) && !ferror(arquivo) && fgets(linha, sizeof linha, arquivo) != NULL) {
        ++numero;

        /* Linha maior que o buffer: não há '\n' no fim do que foi lido. */
        if (strchr(linha, '\n') == NULL && !feof(arquivo)) {
            fprintf(stderr, "persistencia: linha %d muito longa, ignorada\n", numero);
            descartar_resto_da_linha(arquivo);
            continue;
        }

        remover_fim_de_linha(linha);
        if (linha[0] == '\0') {
            continue; /* linha em branco: nada a fazer, sem aviso */
        }

        Resultado resultado = inserir_linha(estoque, linha);
        if (resultado == RES_SEM_MEMORIA) {
            fclose(arquivo);
            return RES_SEM_MEMORIA;
        }
        if (resultado == RES_DUPLICADO) {
            fprintf(stderr, "persistencia: linha %d com código repetido, ignorada\n", numero);
        } else if (resultado != RES_OK) {
            fprintf(stderr, "persistencia: linha %d inválida, ignorada\n", numero);
        }
    }

    fclose(arquivo);
    return RES_OK;
}

/* Grava o cabeçalho e uma linha por produto no arquivo aberto.
 * Devolve 0 se tudo foi escrito ou -1 se algum fprintf falhou. */
static int gravar_produtos(FILE *arquivo, const Estoque *estoque)
{
    /* Sempre gravamos as 7 colunas, mesmo que o arquivo de entrada tivesse 5 ou 6. */
    if (fprintf(arquivo, "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos;restrito_idade\n") < 0) {
        return -1;
    }

    /* Percorre a lista com um ponteiro, do primeiro nó até o NULL final. */
    for (const Produto *p = estoque->inicio; p != NULL; p = p->proximo) {
        if (fprintf(arquivo, "%s;%s;%d;%d;%d;%d;%d\n", p->codigo, p->nome,
                    p->preco_centavos, p->quantidade, p->estoque_minimo,
                    p->custo_centavos, p->restrito_idade) < 0) {
            return -1;
        }
    }
    return 0;
}

/* Grava o estoque em "<caminho>.tmp" e depois renomeia por cima do original.
 * Em qualquer falha, apaga o temporário e devolve RES_ERRO_ARQUIVO. */
Resultado persistencia_salvar(const Estoque *estoque, const char *caminho)
{
    char caminho_tmp[TAMANHO_CAMINHO];
    int tamanho = snprintf(caminho_tmp, sizeof caminho_tmp, "%s.tmp", caminho);
    if (tamanho < 0 || (size_t)tamanho >= sizeof caminho_tmp) {
        return RES_ERRO_ARQUIVO; /* nome de arquivo grande demais */
    }

    FILE *arquivo = fopen(caminho_tmp, "w");
    if (arquivo == NULL) {
        return RES_ERRO_ARQUIVO;
    }

    int ok = gravar_produtos(arquivo, estoque);

    /* fclose pode ser a primeira hora em que o erro de disco aparece,
     * por isso conferimos o retorno dele também. */
    if (fclose(arquivo) != 0) {
        ok = -1;
    }

    /* rename troca o arquivo de forma atômica: ou fica o antigo, ou o novo. */
    if (ok != 0 || rename(caminho_tmp, caminho) != 0) {
        remove(caminho_tmp); /* limpa o temporário que sobrou */
        return RES_ERRO_ARQUIVO;
    }
    return RES_OK;
}
