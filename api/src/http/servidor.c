/* servidor.c — transporte HTTP/1.x de uma thread, exclusivo de 127.0.0.1.
 * Recebe bytes limitados, monta Requisicao, chama roteador e envia Resposta.
 * O handler de sinal só muda uma flag; salvar e liberar fica no fluxo normal. */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "servidor.h"
#include "roteador.h"
#include "view/view_json.h"

static volatile sig_atomic_t parar;

/* Recebe número de sinal e apenas solicita parada; sem funções inseguras no handler. */
static void solicitar_parada(int sinal)
{
    (void)sinal;
    parar = 1;
}

/* Inicializa corpo e status da resposta recebida; sem retorno. */
void resposta_iniciar(Resposta *resposta)
{
    resposta->status = 200;
    texto_iniciar(&resposta->corpo);
}

/* Lê Content-Length decimal limitado; devolve 200, 400 ou 413 e tamanho por saída. */
static int comprimento(const char *texto, size_t *saida)
{
    size_t valor = 0;
    if (*texto == '\0') return 400;
    for (; *texto != '\0'; ++texto) {
        if (*texto < '0' || *texto > '9') return 400;
        valor = valor * 10 + (size_t)(*texto - '0');
        if (valor > LIMITE_CORPO) return 413; /* Para antes de estourar size_t. */
    }
    *saida = valor;
    return 200;
}

/* Divide linha inicial recebida em método/caminho/query; retorna 200 ou 400/413. */
static int linha_inicial(const char *linha, Requisicao *requisicao)
{
    char alvo[LIMITE_CABECALHOS + 1], versao[16], extra;
    if (sscanf(linha, "%15s %8192s %15s %c", requisicao->metodo, alvo, versao, &extra) != 3 ||
        (strcmp(versao, "HTTP/1.1") != 0 && strcmp(versao, "HTTP/1.0") != 0) ||
        alvo[0] != '/' || strchr(alvo, '#') != NULL) return 400;
    for (const char *p = requisicao->metodo; *p != '\0'; ++p) {
        if (*p < 'A' || *p > 'Z') return 400;
    }
    char *query = strchr(alvo, '?');
    requisicao->query[0] = '\0';
    if (query != NULL) {
        *query++ = '\0'; /* Separa o caminho da query no buffer local. */
        memcpy(requisicao->query, query, strlen(query) + 1);
    }
    if (strlen(alvo) >= sizeof requisicao->caminho) return 413;
    memcpy(requisicao->caminho, alvo, strlen(alvo) + 1);
    return 200;
}

/* Analisa cabeçalhos mutáveis; retorna status e comprimento do corpo por saída. */
static int ler_cabecalhos(char *linha, size_t *corpo)
{
    int tem_comprimento = 0, tem_tipo = 0;
    *corpo = 0;
    while (*linha != '\0') {
        char *fim = strstr(linha, "\r\n");
        if (fim == NULL) return 400;
        *fim = '\0'; /* Cada linha termina temporariamente neste endereço. */
        char *dois_pontos = strchr(linha, ':');
        if (dois_pontos == NULL || dois_pontos == linha) return 400;
        *dois_pontos = '\0';
        for (const char *p = linha; *p != '\0'; ++p) {
            if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                  (*p >= '0' && *p <= '9') || *p == '-')) return 400;
        }
        char *valor = dois_pontos + 1;
        while (*valor == ' ' || *valor == '\t') ++valor;
        char *ultimo = valor + strlen(valor);
        while (ultimo > valor && (ultimo[-1] == ' ' || ultimo[-1] == '\t')) *--ultimo = '\0';
        if (strcasecmp(linha, "Content-Length") == 0) {
            if (tem_comprimento++) return 400;
            int status = comprimento(valor, corpo);
            if (status != 200) return status;
        } else if (strcasecmp(linha, "Transfer-Encoding") == 0 || strcasecmp(linha, "Expect") == 0) {
            return 400; /* Não implementamos chunked nem negociação 100-continue. */
        } else if (strcasecmp(linha, "Content-Type") == 0) {
            if (tem_tipo++) return 400;
            const char *tipo = "application/x-www-form-urlencoded";
            size_t tamanho = strlen(tipo);
            if (strncasecmp(valor, tipo, tamanho) != 0 ||
                (valor[tamanho] != '\0' && valor[tamanho] != ';')) return 400;
        }
        linha = fim + 2;
    }
    return *corpo > 0 && !tem_tipo ? 400 : 200;
}

/* Interpreta bytes sem depender de terminador NUL; 0 espera mais, demais são status.
 * Só copia o corpo depois de recebê-lo inteiro conforme Content-Length. */
int servidor_interpretar(const char *bytes, size_t tamanho, Requisicao *requisicao, size_t *esperado)
{
    *esperado = 0;
    size_t cabecalhos = 0;
    for (size_t i = 0; i + 3 < tamanho && i + 4 <= LIMITE_CABECALHOS; ++i) {
        if (memcmp(bytes + i, "\r\n\r\n", 4) == 0) { cabecalhos = i + 4; break; }
    }
    if (cabecalhos == 0) return tamanho >= LIMITE_CABECALHOS ? 413 : 0;
    for (size_t i = 0; i < cabecalhos; ++i) {
        unsigned char letra = (unsigned char)bytes[i];
        if (letra == 0 || letra == 127 || (letra < 32 && letra != '\r' && letra != '\n' && letra != '\t')) return 400;
        if (letra == '\r' && (i + 1 >= cabecalhos || bytes[i + 1] != '\n')) return 400;
        if (letra == '\n' && (i == 0 || bytes[i - 1] != '\r')) return 400;
    }
    char copia[LIMITE_CABECALHOS + 1];
    memcpy(copia, bytes, cabecalhos);
    copia[cabecalhos - 2] = '\0'; /* Remove a linha vazia final, mantém CRLF anterior. */
    char *fim_linha = strstr(copia, "\r\n");
    if (fim_linha == NULL) return 400;
    *fim_linha = '\0';
    int status = linha_inicial(copia, requisicao);
    if (status != 200) return status;
    size_t corpo;
    status = ler_cabecalhos(fim_linha + 2, &corpo);
    if (status != 200) return status;
    *esperado = cabecalhos + corpo;
    if (tamanho < *esperado) return 0;
    if (tamanho > *esperado || memchr(bytes + cabecalhos, '\0', corpo) != NULL) return 400;
    memcpy(requisicao->corpo, bytes + cabecalhos, corpo);
    requisicao->corpo[corpo] = '\0';
    return 200;
}

/* Envia todos os bytes recebidos por parâmetro; retorna 0 ou -1 sem ignorar envio parcial. */
static int enviar_tudo(int cliente, const char *dados, size_t tamanho)
{
    size_t enviados = 0;
    while (enviados < tamanho && !parar) {
        ssize_t n = send(cliente, dados + enviados, tamanho - enviados, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        enviados += (size_t)n;
    }
    return enviados == tamanho ? 0 : -1;
}

/* Envia resposta JSON/CORS recebida; fallback literal evita JSON parcial por falta de memória. */
static void enviar_resposta(int cliente, const Resposta *resposta)
{
    int status = resposta->corpo.erro ? 500 : resposta->status;
    const char *corpo = resposta->corpo.erro ? "{\"erro\":\"Memória insuficiente\",\"codigo\":\"SEM_MEMORIA\"}" : texto_conteudo(&resposta->corpo);
    size_t tamanho = status == 204 ? 0 : strlen(corpo);
    char cabecalhos[512];
    int n = snprintf(cabecalhos, sizeof cabecalhos,
        "HTTP/1.1 %d %s\r\nContent-Type: application/json; charset=utf-8\r\n"
        "Content-Length: %zu\r\nConnection: close\r\nAccess-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n\r\n",
        status, status < 400 ? "OK" : "Erro", tamanho);
    if (n > 0 && (size_t)n < sizeof cabecalhos && enviar_tudo(cliente, cabecalhos, (size_t)n) == 0) {
        enviar_tudo(cliente, corpo, tamanho);
    }
}

/* Lê pedido do socket com limites e delega ao roteador; sempre libera a resposta. */
static void atender_cliente(Contexto *contexto, int cliente)
{
    char bytes[LIMITE_CABECALHOS + LIMITE_CORPO];
    size_t tamanho = 0, esperado = 0;
    Requisicao requisicao;
    int status = 0;
    while (!parar && status == 0 && tamanho < sizeof bytes) {
        ssize_t n = recv(cliente, bytes + tamanho, sizeof bytes - tamanho, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { status = 400; break; }
        tamanho += (size_t)n;
        status = servidor_interpretar(bytes, tamanho, &requisicao, &esperado);
    }
    if (parar) return;
    Resposta resposta;
    resposta_iniciar(&resposta);
    if (status == 200) roteador_atender(contexto, &requisicao, &resposta);
    else view_erro_http(&resposta, status == 413 ? 413 : 400, "INVALIDO",
                         status == 413 ? "Requisição muito grande" : "Requisição inválida ou incompleta");
    enviar_resposta(cliente, &resposta);
    texto_liberar(&resposta.corpo);
}

/* Configura sinais recebidos no processo; retorna -1 se alguma instalação falhar. */
static int configurar_sinais(void)
{
    struct sigaction acao = {0};
    sigemptyset(&acao.sa_mask);
    acao.sa_handler = solicitar_parada;
    if (sigaction(SIGINT, &acao, NULL) < 0 || sigaction(SIGTERM, &acao, NULL) < 0) return -1;
    acao.sa_handler = SIG_IGN;
    return sigaction(SIGPIPE, &acao, NULL);
}

/* Atende contexto na porta de loopback até sinal; fecha sockets e retorna 0/-1.
 * poll limitado e accept não bloqueante evitam corrida entre sinal e accept. */
int servidor_rodar(Contexto *contexto, int porta)
{
    parar = 0;
    if (configurar_sinais() < 0) return -1;
    int servidor = socket(AF_INET, SOCK_STREAM, 0);
    if (servidor < 0) return -1;
    int reutilizar = 1;
    struct sockaddr_in endereco = {0};
    endereco.sin_family = AF_INET;
    endereco.sin_port = htons((unsigned short)porta);
    if (inet_pton(AF_INET, "127.0.0.1", &endereco.sin_addr) != 1 ||
        setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR, &reutilizar, sizeof reutilizar) < 0 ||
        fcntl(servidor, F_SETFL, O_NONBLOCK) < 0 ||
        bind(servidor, (struct sockaddr *)&endereco, sizeof endereco) < 0 || listen(servidor, 16) < 0) {
        close(servidor);
        return -1;
    }
    fprintf(stderr, "API em http://127.0.0.1:%d\n", porta);
    int resultado = 0;
    while (!parar) {
        struct pollfd evento = {servidor, POLLIN, 0};
        int pronto = poll(&evento, 1, 250);
        if (pronto < 0 && errno == EINTR) continue;
        if (pronto < 0) { resultado = -1; break; }
        if (pronto == 0 || parar) continue;
        int cliente = accept(servidor, NULL, NULL);
        if (cliente < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) continue;
            resultado = -1;
            break;
        }
        struct timeval limite = {3, 0};
        /* Define bloqueio com timeout também no socket aceito, para Mac/Linux. */
        if (fcntl(cliente, F_SETFL, 0) == 0 &&
            setsockopt(cliente, SOL_SOCKET, SO_RCVTIMEO, &limite, sizeof limite) == 0 &&
            setsockopt(cliente, SOL_SOCKET, SO_SNDTIMEO, &limite, sizeof limite) == 0) {
            atender_cliente(contexto, cliente);
        }
        close(cliente);
    }
    close(servidor);
    return resultado;
}
