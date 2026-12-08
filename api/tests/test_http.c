/* test_http.c — transporte puro e controllers, sem abrir portas. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "http/roteador.h"

/* Falha com linha/expressão; a avaliação ocorre uma vez. */
#define CONFERE(e) do { if (!(e)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #e); exit(1); } } while (0)

/* Monta chamada de teste e confere status/trecho; libera a resposta, sem retorno. */
static void chamar(Contexto *contexto, const char *metodo, const char *caminho,
                   const char *query, const char *corpo, int status, const char *trecho)
{
    Requisicao requisicao = {0};
    snprintf(requisicao.metodo, sizeof requisicao.metodo, "%s", metodo);
    snprintf(requisicao.caminho, sizeof requisicao.caminho, "%s", caminho);
    snprintf(requisicao.query, sizeof requisicao.query, "%s", query);
    snprintf(requisicao.corpo, sizeof requisicao.corpo, "%s", corpo);
    Resposta resposta;
    resposta_iniciar(&resposta);
    roteador_atender(contexto, &requisicao, &resposta);
    CONFERE(resposta.status == status);
    CONFERE(strstr(texto_conteudo(&resposta.corpo), trecho) != NULL);
    CONFERE(!resposta.corpo.erro);
    texto_liberar(&resposta.corpo);
}

/* Exercita parser incremental e enquadramento HTTP; sem entrada ou retorno. */
static void testar_parser(void)
{
    Requisicao requisicao;
    size_t esperado;
    const char *pedido = "POST /api/produtos?baixo=1 HTTP/1.1\r\nContent-Length: 3\r\n"
                          "Content-Type: application/x-www-form-urlencoded\r\n\r\nx=1";
    CONFERE(servidor_interpretar(pedido, strlen(pedido) - 1, &requisicao, &esperado) == 0);
    CONFERE(esperado == strlen(pedido));
    CONFERE(servidor_interpretar(pedido, strlen(pedido), &requisicao, &esperado) == 200);
    CONFERE(strcmp(requisicao.metodo, "POST") == 0 && strcmp(requisicao.caminho, "/api/produtos") == 0);
    CONFERE(strcmp(requisicao.query, "baixo=1") == 0 && strcmp(requisicao.corpo, "x=1") == 0);
    const char *ruins[] = {
        "GET / HTTP/9\r\n\r\n", "GET / HTTP/1.1\r\nCabecalho\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Length: -1\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n",
        "POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n",
        "POST / HTTP/1.1\r\nContent-Length: 3\r\nContent-Type: text/plain\r\n\r\nx=1"
    };
    for (size_t i = 0; i < sizeof ruins / sizeof ruins[0]; ++i) {
        CONFERE(servidor_interpretar(ruins[i], strlen(ruins[i]), &requisicao, &esperado) == 400);
    }
    const char *grande = "POST / HTTP/1.1\r\nContent-Length: 9999999999999999\r\n\r\n";
    CONFERE(servidor_interpretar(grande, strlen(grande), &requisicao, &esperado) == 413);
    char cabecalhos[LIMITE_CABECALHOS + 1];
    memset(cabecalhos, 'X', sizeof cabecalhos);
    CONFERE(servidor_interpretar(cabecalhos, sizeof cabecalhos, &requisicao, &esperado) == 413);
}

/* Exercita integração interna e persistência sem alterar CSV real; retorna status. */
int main(void)
{
    testar_parser();
    char arquivo[] = "/tmp/caixa-http-XXXXXX";
    int descritor = mkstemp(arquivo);
    CONFERE(descritor >= 0);
    close(descritor);
    Contexto contexto;
    contexto_iniciar(&contexto, arquivo);
    chamar(&contexto, "OPTIONS", "/api/produtos", "", "", 204, "");
    chamar(&contexto, "GET", "/nao-existe", "", "", 404, "ROTA_INEXISTENTE");
    chamar(&contexto, "POST", "/api/produtos", "", "codigo=A1", 400, "INVALIDO");
    chamar(&contexto, "POST", "/api/produtos", "", "codigo=A1&nome=Cafe&preco_centavos=250&quantidade=5&estoque_minimo=5", 201, "Cafe");
    chamar(&contexto, "GET", "/api/produtos", "busca=cAF&baixo=1", "", 200, "\"total\":1");
    chamar(&contexto, "GET", "/api/produtos", "busca=ausente&baixo=1", "", 200, "\"total\":0");
    chamar(&contexto, "POST", "/api/carrinho/itens", "", "codigo=A1", 200, "\"total_centavos\":250");
    chamar(&contexto, "DELETE", "/api/produtos/A1", "", "", 409, "EM_USO");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=dinheiro&recebido_centavos=249", 402, "PAGAMENTO_INSUFICIENTE");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=dinheiro&recebido_centavos=500", 201, "\"troco_centavos\":250");
    CONFERE(contexto.estoque.inicio->quantidade == 4 && carrinho_vazio(&contexto.carrinho));
    chamar(&contexto, "GET", "/api/pagamento", "", "", 200, "\"pagamento\":null");
    chamar(&contexto, "POST", "/api/carrinho/itens", "", "codigo=A1", 200, "\"total_centavos\":250");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=pix", 202, "\"estado\":\"pendente\"");
    chamar(&contexto, "POST", "/api/carrinho/itens", "", "codigo=A1", 409, "PAGAMENTO_PENDENTE");
    chamar(&contexto, "PUT", "/api/carrinho/itens/A1", "", "quantidade=2", 409, "PAGAMENTO_PENDENTE");
    chamar(&contexto, "DELETE", "/api/carrinho/itens/A1", "", "", 409, "PAGAMENTO_PENDENTE");
    chamar(&contexto, "DELETE", "/api/carrinho", "", "", 409, "PAGAMENTO_PENDENTE");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=dinheiro&recebido_centavos=500", 409, "PAGAMENTO_PENDENTE");
    chamar(&contexto, "POST", "/api/pagamento/simular", "", "resultado=outro", 400, "INVALIDO");
    chamar(&contexto, "POST", "/api/pagamento/simular", "", "resultado=recusado", 200, "\"estado\":\"recusado\"");
    chamar(&contexto, "PUT", "/api/carrinho/itens/A1", "", "quantidade=2", 200, "\"total_centavos\":500");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=cartao", 202, "\"tentativas\":2");
    contexto.estoque.inicio->quantidade = 0;
    chamar(&contexto, "POST", "/api/pagamento/simular", "", "resultado=aprovado", 409, "SEM_ESTOQUE");
    chamar(&contexto, "GET", "/api/pagamento", "", "", 200, "\"estado\":\"recusado\"");
    contexto.estoque.inicio->quantidade = 4;
    chamar(&contexto, "DELETE", "/api/pagamento", "", "", 200, "\"pagamento\":null");
    chamar(&contexto, "POST", "/api/pagamento/simular", "", "resultado=aprovado", 409, "SEM_PAGAMENTO_PENDENTE");
    chamar(&contexto, "POST", "/api/carrinho/pagamento", "", "forma=cartao", 202, "\"tentativas\":1");
    chamar(&contexto, "DELETE", "/api/pagamento", "", "", 200, "\"pagamento\":null");
    chamar(&contexto, "DELETE", "/api/carrinho", "", "", 200, "\"itens\":[]");
    /* Caminho impossível: decisão do CTO mantém a operação e o sucesso. */
    contexto.arquivo_csv = "/diretorio-inexistente-caixa/dados.csv";
    chamar(&contexto, "POST", "/api/produtos/A1/entrada", "", "quantidade=1", 200, "\"quantidade\":5");
    CONFERE(contexto.estoque.inicio->quantidade == 5);
    contexto.arquivo_csv = arquivo;
    contexto_salvar(&contexto);
    unlink(contexto.historico.arquivo_vendas);
    unlink(contexto.historico.arquivo_movimentos);
    contexto_liberar(&contexto);
    CONFERE(unlink(arquivo) == 0);
    puts("HTTP: parser, roteamento, views e controllers passaram.");
    return 0;
}
