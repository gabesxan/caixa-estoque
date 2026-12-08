/* test_persistencia.c — testes do CSV: gravar, ler de volta e casos de erro.
 * Cada cenário usa arquivos temporários em /tmp e os apaga ao terminar.
 * O teste do produtos.csv funciona tanto a partir de api/ (make test) quanto
 * a partir da raiz da worktree (comando de compilação manual). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "model/persistencia.h"

static int verificacoes;

/* CONFERE avalia a expressão uma vez; em falha mostra arquivo e linha.
 * do/while permite usar a macro como uma instrução normal, com ';'. */
#define CONFERE(expressao) do { \
    ++verificacoes; \
    if (!(expressao)) { \
        fprintf(stderr, "%s:%d: falhou: %s\n", __FILE__, __LINE__, #expressao); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Cria um arquivo temporário vazio em /tmp e devolve o caminho em "caminho". */
static void criar_temporario(char *caminho, size_t tamanho)
{
    /* mkstemp troca XXXXXX por um nome único e já cria o arquivo. */
    snprintf(caminho, tamanho, "/tmp/persistencia_XXXXXX");
    int descritor = mkstemp(caminho);
    CONFERE(descritor != -1);
    close(descritor);
}

/* Escreve "texto" inteiro no arquivo, substituindo o conteúdo anterior. */
static void escrever_arquivo(const char *caminho, const char *texto)
{
    FILE *arquivo = fopen(caminho, "w");
    CONFERE(arquivo != NULL);
    CONFERE(fputs(texto, arquivo) >= 0);
    CONFERE(fclose(arquivo) == 0);
}

/* Confere se o produto da posição "numero" da lista tem os dados esperados. */
static void conferir_produto(const Estoque *estoque, int numero,
                             const char *codigo, const char *nome,
                             int preco, int quantidade, int minimo)
{
    const Produto *p = estoque->inicio;
    for (int i = 0; i < numero && p != NULL; i++) {
        p = p->proximo;
    }
    CONFERE(p != NULL);
    CONFERE(strcmp(p->codigo, codigo) == 0);
    CONFERE(strcmp(p->nome, nome) == 0);
    CONFERE(p->preco_centavos == preco);
    CONFERE(p->quantidade == quantidade);
    CONFERE(p->estoque_minimo == minimo);
}

/* Salvar e carregar devolvem os mesmos dados, na mesma ordem (por código). */
static void testar_salvar_e_carregar(void)
{
    char caminho[64];
    criar_temporario(caminho, sizeof caminho);

    Estoque original;
    estoque_iniciar(&original);
    /* Inserido fora de ordem: a lista deve gravar ordenada pelo código. */
    CONFERE(estoque_inserir(&original, produto_criar("7890003", "Pão", 629, 2, 4)) == RES_OK);
    CONFERE(estoque_inserir(&original, produto_criar("7890001", "Água", 250, 40, 10)) == RES_OK);
    CONFERE(estoque_inserir(&original, produto_criar("7890002", "Café", 1259, 10, 4)) == RES_OK);

    CONFERE(persistencia_salvar(&original, caminho) == RES_OK);

    /* O temporário não pode sobrar depois do rename. */
    char tmp[80];
    snprintf(tmp, sizeof tmp, "%s.tmp", caminho);
    FILE *sobra = fopen(tmp, "r");
    CONFERE(sobra == NULL);

    Estoque lido;
    estoque_iniciar(&lido);
    CONFERE(persistencia_carregar(&lido, caminho) == RES_OK);
    CONFERE(lido.tamanho == 3);
    conferir_produto(&lido, 0, "7890001", "Água", 250, 40, 10);
    conferir_produto(&lido, 1, "7890002", "Café", 1259, 10, 4);
    conferir_produto(&lido, 2, "7890003", "Pão", 629, 2, 4);

    estoque_liberar(&lido);
    estoque_liberar(&original);
    remove(caminho);
}

/* Arquivo que não existe devolve erro de arquivo e não insere nada. */
static void testar_arquivo_inexistente(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);

    CONFERE(persistencia_carregar(&estoque, "/tmp/nao_existe_xyz/estoque.csv") == RES_ERRO_ARQUIVO);
    CONFERE(estoque.tamanho == 0);

    estoque_liberar(&estoque);
}

/* Salvar em pasta que não existe devolve erro de arquivo. */
static void testar_salvar_em_pasta_inexistente(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);

    CONFERE(persistencia_salvar(&estoque, "/tmp/nao_existe_xyz/estoque.csv") == RES_ERRO_ARQUIVO);

    estoque_liberar(&estoque);
}

/* Linhas com número inválido, campo faltando, sobrando ou nome vazio são
 * puladas; só as linhas boas entram. */
static void testar_linhas_invalidas_ignoradas(void)
{
    char caminho[64];
    criar_temporario(caminho, sizeof caminho);

    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo\n"
        "7890001;Cafe;250;10;2\n"
        "7890002;Pao;abc;10;2\n"        /* preço não é número */
        "7890003;;250;10;2\n"           /* nome vazio */
        "7890004;Leite;0;10;2\n"        /* preço zero: fora da regra */
        "7890005;Campos;1;2\n"          /* só 4 campos */
        "78-9;Codigo ruim;100;5;1\n"    /* código com caractere inválido */
        "7890006;Sal;100;5;1\n"
        "7890007;Extra;100;5;1;sobra\n" /* 6 campos */
        "\n");                          /* linha em branco: sem aviso */

    Estoque estoque;
    estoque_iniciar(&estoque);
    CONFERE(persistencia_carregar(&estoque, caminho) == RES_OK);
    CONFERE(estoque.tamanho == 2);
    conferir_produto(&estoque, 0, "7890001", "Cafe", 250, 10, 2);
    conferir_produto(&estoque, 1, "7890006", "Sal", 100, 5, 1);

    estoque_liberar(&estoque);
    remove(caminho);
}

/* Código repetido: fica a primeira ocorrência, a repetida é descartada e
 * liberada, sem vazar memória (conferido com o leaks / LeakSanitizer). */
static void testar_codigo_duplicado(void)
{
    char caminho[64];
    criar_temporario(caminho, sizeof caminho);

    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo\n"
        "7890001;Cafe;250;10;2\n"
        "7890001;Outro;999;1;1\n"       /* repetido: deve ser ignorado */
        "7890002;Pao;300;5;2\n");

    Estoque estoque;
    estoque_iniciar(&estoque);
    CONFERE(persistencia_carregar(&estoque, caminho) == RES_OK);
    CONFERE(estoque.tamanho == 2);
    conferir_produto(&estoque, 0, "7890001", "Cafe", 250, 10, 2);
    conferir_produto(&estoque, 1, "7890002", "Pao", 300, 5, 2);

    estoque_liberar(&estoque);
    remove(caminho);
}

/* Devolve o caminho do produtos.csv de exemplo. O make roda os testes dentro
 * de api/, e o comando manual roda da raiz; por isso testamos os dois caminhos. */
static const char *caminho_csv_do_projeto(void)
{
    FILE *teste = fopen("data/produtos.csv", "r");
    if (teste != NULL) {
        fclose(teste);
        return "data/produtos.csv";   /* executado dentro de api/ */
    }
    return "api/data/produtos.csv";   /* executado da raiz da worktree */
}

/* O arquivo de exemplo do projeto deve trazer 13 produtos. */
static void testar_csv_do_projeto(void)
{
    Estoque estoque;
    estoque_iniciar(&estoque);

    CONFERE(persistencia_carregar(&estoque, caminho_csv_do_projeto()) == RES_OK);
    CONFERE(estoque.tamanho == 13);

    estoque_liberar(&estoque);
}

/* Lê o arquivo inteiro para uma string (cabe nos testes, que são pequenos). */
static void ler_arquivo(const char *caminho, char *destino, size_t tamanho)
{
    FILE *arquivo = fopen(caminho, "r");
    CONFERE(arquivo != NULL);
    size_t lidos = fread(destino, 1, tamanho - 1, arquivo);
    destino[lidos] = '\0';
    fclose(arquivo);
}

/* Formato com custo (6 colunas), formato antigo (5 colunas) e ida e volta. */
static void testar_custo_no_csv(void)
{
    char caminho[64];
    criar_temporario(caminho, sizeof caminho);

    /* 6 colunas: o custo é lido. */
    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos\n"
        "7890001;Cafe;250;10;2;160\n");
    Estoque novo;
    estoque_iniciar(&novo);
    CONFERE(persistencia_carregar(&novo, caminho) == RES_OK);
    CONFERE(novo.inicio != NULL && novo.inicio->custo_centavos == 160);
    estoque_liberar(&novo);

    /* 5 colunas (arquivo antigo): carrega e o custo vira 0, sem inventar. */
    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo\n"
        "7890002;Pao;300;5;2\n");
    Estoque antigo;
    estoque_iniciar(&antigo);
    CONFERE(persistencia_carregar(&antigo, caminho) == RES_OK);
    CONFERE(antigo.tamanho == 1 && antigo.inicio->custo_centavos == 0);
    estoque_liberar(&antigo);

    /* Custo inválido (texto ou negativo) faz a linha ser recusada. */
    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos\n"
        "7890003;Leite;499;3;1;abc\n"
        "7890004;Sal;100;1;0;-5\n"
        "7890005;Suco;500;1;0;250\n");
    Estoque ruim;
    estoque_iniciar(&ruim);
    CONFERE(persistencia_carregar(&ruim, caminho) == RES_OK);
    CONFERE(ruim.tamanho == 1 && ruim.inicio->custo_centavos == 250);
    estoque_liberar(&ruim);

    /* Ida e volta: salvar escreve 6 colunas e o custo volta igual. */
    Estoque original;
    estoque_iniciar(&original);
    Produto *produto = produto_criar("7890006", "Cafe", 1259, 10, 4);
    CONFERE(produto != NULL);
    CONFERE(produto_definir_custo(produto, 831) == RES_OK);
    CONFERE(estoque_inserir(&original, produto) == RES_OK);
    CONFERE(persistencia_salvar(&original, caminho) == RES_OK);

    char conteudo[1024];
    ler_arquivo(caminho, conteudo, sizeof conteudo);
    CONFERE(strstr(conteudo, "estoque_minimo;custo_centavos;restrito_idade\n") != NULL);
    CONFERE(strstr(conteudo, "7890006;Cafe;1259;10;4;831;0\n") != NULL);

    Estoque lido;
    estoque_iniciar(&lido);
    CONFERE(persistencia_carregar(&lido, caminho) == RES_OK);
    CONFERE(lido.inicio != NULL && lido.inicio->custo_centavos == 831);
    estoque_liberar(&lido);
    estoque_liberar(&original);
    remove(caminho);
}

/* 7ª coluna restrito_idade (C3): 7 colunas leem 0/1; 5 e 6 continuam
 * carregando com restrito = 0; valor fora de 0/1 recusa a linha; salvar
 * grava as 7 colunas e o +18 volta igual. */
static void testar_restrito_idade_no_csv(void)
{
    char caminho[64];
    criar_temporario(caminho, sizeof caminho);

    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos;restrito_idade\n"
        "CERV1;Cerveja;599;10;2;350;1\n"
        "PAO1;Pao;100;10;2;60;0\n"
        "RUIM1;Ruim;100;1;0;0;2\n"
        "RUIM2;Ruim;100;1;0;0;sim\n"
        "RUIM3;Ruim;100;1;0;0;1;extra\n");
    Estoque sete;
    estoque_iniciar(&sete);
    CONFERE(persistencia_carregar(&sete, caminho) == RES_OK);
    CONFERE(sete.tamanho == 2);
    CONFERE(estoque_buscar(&sete, "CERV1") != NULL && estoque_buscar(&sete, "CERV1")->restrito_idade == 1);
    CONFERE(estoque_buscar(&sete, "CERV1")->custo_centavos == 350);
    CONFERE(estoque_buscar(&sete, "PAO1") != NULL && estoque_buscar(&sete, "PAO1")->restrito_idade == 0);

    /* Ida e volta: salvar escreve as 7 colunas. */
    CONFERE(persistencia_salvar(&sete, caminho) == RES_OK);
    char conteudo[1024];
    ler_arquivo(caminho, conteudo, sizeof conteudo);
    CONFERE(strncmp(conteudo, "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos;restrito_idade\n", 83) == 0);
    CONFERE(strstr(conteudo, "CERV1;Cerveja;599;10;2;350;1\n") != NULL);
    CONFERE(strstr(conteudo, "PAO1;Pao;100;10;2;60;0\n") != NULL);
    Estoque lido;
    estoque_iniciar(&lido);
    CONFERE(persistencia_carregar(&lido, caminho) == RES_OK);
    CONFERE(lido.tamanho == 2 && estoque_buscar(&lido, "CERV1")->restrito_idade == 1);
    estoque_liberar(&lido);
    estoque_liberar(&sete);

    /* 6 e 5 colunas (arquivos antigos): restrito = 0. */
    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos\n"
        "SEIS1;Seis;100;1;0;50\n");
    Estoque seis;
    estoque_iniciar(&seis);
    CONFERE(persistencia_carregar(&seis, caminho) == RES_OK);
    CONFERE(seis.tamanho == 1 && seis.inicio->restrito_idade == 0 && seis.inicio->custo_centavos == 50);
    estoque_liberar(&seis);
    escrever_arquivo(caminho,
        "codigo;nome;preco_centavos;quantidade;estoque_minimo\n"
        "CINCO1;Cinco;100;1;0\n");
    Estoque cinco;
    estoque_iniciar(&cinco);
    CONFERE(persistencia_carregar(&cinco, caminho) == RES_OK);
    CONFERE(cinco.tamanho == 1 && cinco.inicio->restrito_idade == 0);
    estoque_liberar(&cinco);
    remove(caminho);
}

int main(void)
{
    testar_custo_no_csv();
    testar_restrito_idade_no_csv();
    testar_salvar_e_carregar();
    testar_arquivo_inexistente();
    testar_salvar_em_pasta_inexistente();
    testar_linhas_invalidas_ignoradas();
    testar_codigo_duplicado();
    testar_csv_do_projeto();

    printf("test_persistencia: %d verificações passaram\n", verificacoes);
    return 0;
}
