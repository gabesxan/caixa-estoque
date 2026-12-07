/* servidor.c — CAMADA HTTP: transporte (socket) e leitura do pedido.
 *
 * Papel no MVC: fica antes do roteador. Abre a porta, aceita conexões,
 * lê os bytes do pedido, confere se o HTTP está bem formado, chama o
 * roteador e envia a resposta JSON. Não sabe nada sobre produtos ou vendas.
 *
 * Modelo de execução: UMA thread, UM pedido por vez. Serve para um totem.
 * O handler de sinal (Ctrl+C) só muda uma flag; salvar e liberar a memória
 * acontecem no main, fora do handler (ver main.c). */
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

/* "volatile" avisa o compilador que esta variável pode mudar fora do fluxo
 * normal (dentro do handler de sinal), então ele não deve guardá-la em
 * registrador. "sig_atomic_t" garante que a leitura e a escrita são de uma
 * vez só. É o único tipo seguro para escrever dentro de um handler. */
static volatile sig_atomic_t parar;

/* Handler de SIGINT/SIGTERM: o sistema o chama quando chega o sinal.
 * Só marca "parar = 1". Não chamamos printf nem free aqui, porque essas
 * funções não são seguras dentro de um sinal (podem interromper o próprio
 * printf do programa no meio). "sinal" não é usado: o nome só mantém a assinatura. */
static void solicitar_parada(int sinal)
{
    (void)sinal;
    parar = 1;
}

/* Prepara uma resposta vazia: status 200 e corpo de texto vazio.
 * Quem chama depois preenche o corpo ou troca o status. Não devolve valor. */
void resposta_iniciar(Resposta *resposta)
{
    resposta->status = 200;
    texto_iniciar(&resposta->corpo);
}

/* Converte o valor do cabeçalho Content-Length (texto decimal) em número.
 * Retorno: 200 se deu certo (tamanho em "saida"), 400 se não é número,
 * 413 se passa do limite de corpo. Cada byte é conferido, e o valor é
 * parado antes de estourar, porque ultrapassar size_t faria a conta dar a volta. */
static int comprimento(const char *texto, size_t *saida)
{
    size_t valor = 0;
    if (*texto == '\0') return 400;
    for (; *texto != '\0'; ++texto) {
        if (*texto < '0' || *texto > '9') return 400;
        valor = valor * 10 + (size_t)(*texto - '0'); /* Desloca uma casa decimal e soma o dígito. */
        if (valor > LIMITE_CORPO) return 413; /* Para antes de estourar size_t. */
    }
    *saida = valor;
    return 200;
}

/* Divide a linha inicial, por exemplo "GET /api/produtos?busca=a HTTP/1.1",
 * em método, caminho e query, e grava o resultado em "requisicao".
 * Retorno: 200 se a linha é válida; 400 se mal formada ou versão não aceita;
 * 413 se o caminho não cabe no buffer da requisição. */
static int linha_inicial(const char *linha, Requisicao *requisicao)
{
    char alvo[LIMITE_CABECALHOS + 1], versao[16], extra;
    /* sscanf com "extra": se sobrar um quarto pedaço, o retorno não é 3 e recusamos. */
    if (sscanf(linha, "%15s %8192s %15s %c", requisicao->metodo, alvo, versao, &extra) != 3 ||
        (strcmp(versao, "HTTP/1.1") != 0 && strcmp(versao, "HTTP/1.0") != 0) ||
        alvo[0] != '/' || strchr(alvo, '#') != NULL) return 400;
    /* O método tem que ser só letras maiúsculas (GET, POST...). */
    for (const char *p = requisicao->metodo; *p != '\0'; ++p) {
        if (*p < 'A' || *p > 'Z') return 400;
    }
    char *query = strchr(alvo, '?');
    requisicao->query[0] = '\0';
    if (query != NULL) {
        *query++ = '\0'; /* Troca o '?' por '\0': o caminho termina ali. "query" anda 1 posição. */
        memcpy(requisicao->query, query, strlen(query) + 1);
    }
    if (strlen(alvo) >= sizeof requisicao->caminho) return 413;
    memcpy(requisicao->caminho, alvo, strlen(alvo) + 1);
    return 200;
}

/* Lê os cabeçalhos HTTP (um por linha, no formato "Nome: valor") e confere
 * os que importam. "linha" aponta para o começo da lista de cabeçalhos e é
 * ALTERADO: trocamos ':' e "\r\n" por '\0' para cortar as strings no lugar.
 * "corpo" recebe o Content-Length (0 se não houver).
 * Retorno: 200 se tudo bem; 400 ou 413 se algo estiver errado. */
static int ler_cabecalhos(char *linha, size_t *corpo)
{
    int tem_comprimento = 0, tem_tipo = 0;
    *corpo = 0;
    while (*linha != '\0') {
        char *fim = strstr(linha, "\r\n"); /* Onde esta linha acaba. */
        if (fim == NULL) return 400;
        *fim = '\0'; /* Cada linha termina temporariamente neste endereço. */
        char *dois_pontos = strchr(linha, ':');
        if (dois_pontos == NULL || dois_pontos == linha) return 400;
        *dois_pontos = '\0'; /* "linha" agora é só o nome do cabeçalho. */
        /* Nome do cabeçalho: só letras, dígitos e '-'. */
        for (const char *p = linha; *p != '\0'; ++p) {
            if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                  (*p >= '0' && *p <= '9') || *p == '-')) return 400;
        }
        /* Valor: pula espaços no início e no fim. "valor" é um ponteiro para o
         * primeiro caractere depois dos espaços; "ultimo" anda para trás. */
        char *valor = dois_pontos + 1;
        while (*valor == ' ' || *valor == '\t') ++valor;
        char *ultimo = valor + strlen(valor);
        while (ultimo > valor && (ultimo[-1] == ' ' || ultimo[-1] == '\t')) *--ultimo = '\0';
        /* strcasecmp compara ignorando maiúsculas: "content-length" = "Content-Length". */
        if (strcasecmp(linha, "Content-Length") == 0) {
            if (tem_comprimento++) return 400; /* Duas vezes = pedido ambíguo. */
            int status = comprimento(valor, corpo);
            if (status != 200) return status;
        } else if (strcasecmp(linha, "Transfer-Encoding") == 0 || strcasecmp(linha, "Expect") == 0) {
            return 400; /* Não implementamos chunked nem negociação 100-continue. */
        } else if (strcasecmp(linha, "Content-Type") == 0) {
            if (tem_tipo++) return 400;
            const char *tipo = "application/x-www-form-urlencoded";
            size_t tamanho = strlen(tipo);
            /* Aceita o tipo exato ou seguido de ';' (ex.: "...; charset=utf-8"). */
            if (strncasecmp(valor, tipo, tamanho) != 0 ||
                (valor[tamanho] != '\0' && valor[tamanho] != ';')) return 400;
        }
        linha = fim + 2; /* Pula o "\r\n" que acabamos de cortar: começa a próxima linha. */
    }
    /* Corpo sem Content-Type de formulário é erro: não sabemos como ler. */
    return *corpo > 0 && !tem_tipo ? 400 : 200;
}

/* Interpreta os bytes recebidos até agora. Chamada a cada pedaço que chega,
 * porque o TCP pode entregar o pedido em várias partes.
 *
 * Retorno:
 *   0   → ainda faltam bytes (continue recebendo);
 *   200 → pedido completo e válido (em "requisicao");
 *   outro → erro HTTP (400 ou 413), a ser respondido.
 * "esperado" recebe quantos bytes o pedido inteiro deve ter.
 *
 * Não confia no '\0': o pedido pode ter bytes binários. Por isso usamos
 * "tamanho" e memcmp/memchr, nunca strlen. Copiamos o corpo só depois de
 * recebê-lo inteiro. */
int servidor_interpretar(const char *bytes, size_t tamanho, Requisicao *requisicao, size_t *esperado)
{
    *esperado = 0;
    size_t cabecalhos = 0;
    /* Procura a linha vazia que separa cabeçalhos e corpo: "\r\n\r\n". */
    for (size_t i = 0; i + 3 < tamanho && i + 4 <= LIMITE_CABECALHOS; ++i) {
        if (memcmp(bytes + i, "\r\n\r\n", 4) == 0) { cabecalhos = i + 4; break; }
    }
    if (cabecalhos == 0) return tamanho >= LIMITE_CABECALHOS ? 413 : 0;
    /* Confere caracteres estranhos e CRLF: todo '\n' precisa de um '\r' antes. */
    for (size_t i = 0; i < cabecalhos; ++i) {
        unsigned char letra = (unsigned char)bytes[i];
        if (letra == 0 || letra == 127 || (letra < 32 && letra != '\r' && letra != '\n' && letra != '\t')) return 400;
        if (letra == '\r' && (i + 1 >= cabecalhos || bytes[i + 1] != '\n')) return 400;
        if (letra == '\n' && (i == 0 || bytes[i - 1] != '\r')) return 400;
    }
    /* Copiamos o cabeçalho para um buffer local para poder cortá-lo com '\0'
     * sem estragar os bytes recebidos. */
    char copia[LIMITE_CABECALHOS + 1];
    memcpy(copia, bytes, cabecalhos);
    copia[cabecalhos - 2] = '\0'; /* Remove a linha vazia final, mantém CRLF anterior. */
    char *fim_linha = strstr(copia, "\r\n"); /* Fim da linha inicial, ex.: "GET / HTTP/1.1". */
    if (fim_linha == NULL) return 400;
    *fim_linha = '\0';
    int status = linha_inicial(copia, requisicao);
    if (status != 200) return status;
    size_t corpo;
    status = ler_cabecalhos(fim_linha + 2, &corpo); /* +2 pula o "\r\n" já cortado. */
    if (status != 200) return status;
    *esperado = cabecalhos + corpo; /* Tamanho total que o pedido deve ter. */
    if (tamanho < *esperado) return 0; /* Ainda não chegou tudo. */
    /* Se chegou mais do que o pedido, ou o corpo tem '\0', recusamos. */
    if (tamanho > *esperado || memchr(bytes + cabecalhos, '\0', corpo) != NULL) return 400;
    memcpy(requisicao->corpo, bytes + cabecalhos, corpo);
    requisicao->corpo[corpo] = '\0'; /* Fecha o corpo como texto C. */
    return 200;
}

/* Envia todos os bytes do bloco "dados" pelo socket. send() pode enviar só
 * parte de uma vez, então repetimos até acabar. Retorno: 0 se enviou tudo,
 * -1 se a conexão caiu ou o tempo acabou. */
static int enviar_tudo(int cliente, const char *dados, size_t tamanho)
{
    size_t enviados = 0;
    while (enviados < tamanho && !parar) {
        ssize_t n = send(cliente, dados + enviados, tamanho - enviados, 0);
        if (n < 0 && errno == EINTR) continue; /* Um sinal interrompeu: tenta de novo. */
        if (n <= 0) return -1;
        enviados += (size_t)n; /* Avança o ponteiro lógico "dados + enviados". */
    }
    return enviados == tamanho ? 0 : -1;
}

/* Monta cabeçalhos HTTP e corpo JSON e envia ao cliente.
 * Se a memória acabou durante a montagem do corpo, envia um erro fixo,
 * para não mandar um JSON pela metade. Não devolve valor: se o envio falhar,
 * simplesmente encerramos a conexão. */
static void enviar_resposta(int cliente, const Resposta *resposta)
{
    int status = resposta->corpo.erro ? 500 : resposta->status;
    const char *corpo = resposta->corpo.erro ? "{\"erro\":\"Memória insuficiente\",\"codigo\":\"SEM_MEMORIA\"}" : texto_conteudo(&resposta->corpo);
    size_t tamanho = status == 204 ? 0 : strlen(corpo); /* 204 (sem conteúdo) não tem corpo. */
    char cabecalhos[512];
    /* snprintf escreve no máximo 512 bytes e devolve o total que "queria" escrever.
     * CORS: o Access-Control-Allow-Origin libera o front (outra porta) a chamar a API. */
    int n = snprintf(cabecalhos, sizeof cabecalhos,
        "HTTP/1.1 %d %s\r\nContent-Type: application/json; charset=utf-8\r\n"
        "Content-Length: %zu\r\nConnection: close\r\nAccess-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n\r\n",
        status, status < 400 ? "OK" : "Erro", tamanho);
    /* Só envia se o cabeçalho coube no buffer (n < sizeof) e foi enviado inteiro. */
    if (n > 0 && (size_t)n < sizeof cabecalhos && enviar_tudo(cliente, cabecalhos, (size_t)n) == 0) {
        enviar_tudo(cliente, corpo, tamanho);
    }
}

/* Lê um pedido completo do cliente, chama o roteador e envia a resposta.
 * Sempre libera o texto da resposta no fim, mesmo quando algo falha. */
static void atender_cliente(Contexto *contexto, int cliente)
{
    /* Buffer de pilha com espaço para cabeçalhos + corpo: nada de malloc aqui. */
    char bytes[LIMITE_CABECALHOS + LIMITE_CORPO];
    size_t tamanho = 0, esperado = 0;
    Requisicao requisicao;
    int status = 0; /* 0 = ainda esperando mais bytes. */
    /* Laço de leitura: recv() devolve os bytes que já chegaram (pode ser pouco).
     * "bytes + tamanho" é o endereço onde o próximo pedaço deve ser escrito. */
    while (!parar && status == 0 && tamanho < sizeof bytes) {
        ssize_t n = recv(cliente, bytes + tamanho, sizeof bytes - tamanho, 0);
        if (n < 0 && errno == EINTR) continue; /* Sinal chegou: tenta de novo. */
        if (n <= 0) { status = 400; break; }   /* 0 = cliente fechou; <0 = erro/timeout. */
        tamanho += (size_t)n;
        status = servidor_interpretar(bytes, tamanho, &requisicao, &esperado);
    }
    if (parar) return; /* Estamos encerrando: nem responde. */
    Resposta resposta;
    resposta_iniciar(&resposta);
    /* status == 0 aqui quer dizer que o buffer encheu sem o pedido ficar completo. */
    if (status == 200) roteador_atender(contexto, &requisicao, &resposta);
    else view_erro_http(&resposta, status == 413 ? 413 : 400, "INVALIDO",
                         status == 413 ? "Requisição muito grande" : "Requisição inválida ou incompleta");
    enviar_resposta(cliente, &resposta);
    texto_liberar(&resposta.corpo); /* Quem criou a memória da resposta a libera. */
}

/* Instala os tratadores de sinal. Ctrl+C e SIGTERM pedem parada pelo handler.
 * SIGPIPE é ignorado: sem isso, escrever num socket já fechado mataria o
 * processo; com ele ignorado, send() só devolve erro, que tratamos.
 * Retorno: 0 se todas as instalações deram certo; -1 se alguma falhou. */
static int configurar_sinais(void)
{
    struct sigaction acao = {0}; /* Zera tudo: não queremos flags herdadas por acaso. */
    sigemptyset(&acao.sa_mask);
    acao.sa_handler = solicitar_parada;
    if (sigaction(SIGINT, &acao, NULL) < 0 || sigaction(SIGTERM, &acao, NULL) < 0) return -1;
    acao.sa_handler = SIG_IGN; /* SIG_IGN = "ignore este sinal". */
    return sigaction(SIGPIPE, &acao, NULL);
}

/* Sobe o servidor em 127.0.0.1 na porta dada e atende pedidos até um sinal de
 * parada. Retorno: 0 se encerrou normalmente; -1 se algo falhou (socket, bind...).
 *
 * Fluxo de sockets POSIX (a sequência que o aluno deve memorizar):
 *   socket()  → cria o "ponto de comunicação" (descritor de arquivo);
 *   setsockopt() → SO_REUSEADDR deixa reiniciar logo após fechar;
 *   bind()    → associa o socket a endereço e porta;
 *   listen()  → vira um socket de espera de conexões;
 *   accept()  → tira da fila uma conexão e cria um socket só para ela.
 *
 * poll() com 250 ms de limite: espera o socket ficar pronto e volta a
 * conferir a flag "parar" de tempos em tempos. O socket de escuta fica não
 * bloqueante: se a conexão sumir entre o poll e o accept, accept não trava. */
int servidor_rodar(Contexto *contexto, int porta)
{
    parar = 0;
    if (configurar_sinais() < 0) return -1;
    int servidor = socket(AF_INET, SOCK_STREAM, 0); /* TCP (SOCK_STREAM). */
    if (servidor < 0) return -1;
    int reutilizar = 1;
    struct sockaddr_in endereco = {0};
    endereco.sin_family = AF_INET;                       /* Endereços IPv4. */
    endereco.sin_port = htons((unsigned short)porta);    /* Ordem de bytes da rede (big-endian). */
    /* inet_pton grava 127.0.0.1 no endereço: só aceita conexões desta máquina. */
    if (inet_pton(AF_INET, "127.0.0.1", &endereco.sin_addr) != 1 ||
        setsockopt(servidor, SOL_SOCKET, SO_REUSEADDR, &reutilizar, sizeof reutilizar) < 0 ||
        fcntl(servidor, F_SETFL, O_NONBLOCK) < 0 ||
        bind(servidor, (struct sockaddr *)&endereco, sizeof endereco) < 0 || listen(servidor, 16) < 0) {
        close(servidor); /* Qualquer falha acima: fecha o socket e avisa. */
        return -1;
    }
    fprintf(stderr, "API em http://127.0.0.1:%d\n", porta);
    int resultado = 0;
    while (!parar) {
        struct pollfd evento = {servidor, POLLIN, 0}; /* "Me avise quando houver conexão." */
        int pronto = poll(&evento, 1, 250);
        if (pronto < 0 && errno == EINTR) continue; /* Sinal: volta ao laço e confere "parar". */
        if (pronto < 0) { resultado = -1; break; }
        if (pronto == 0 || parar) continue;        /* Nada chegou em 250 ms. */
        int cliente = accept(servidor, NULL, NULL); /* Novo socket só para este cliente. */
        if (cliente < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) continue;
            resultado = -1;
            break;
        }
        struct timeval limite = {3, 0}; /* 3 segundos sem dados = desiste. */
        /* Define bloqueio com timeout também no socket aceito, para Mac/Linux.
         * Em alguns sistemas o socket aceito herda O_NONBLOCK do de escuta;
         * F_SETFL com 0 limpa a flag. Os timeouts evitam que um cliente lento
         * trave o servidor, que atende um pedido por vez. */
        if (fcntl(cliente, F_SETFL, 0) == 0 &&
            setsockopt(cliente, SOL_SOCKET, SO_RCVTIMEO, &limite, sizeof limite) == 0 &&
            setsockopt(cliente, SOL_SOCKET, SO_SNDTIMEO, &limite, sizeof limite) == 0) {
            atender_cliente(contexto, cliente);
        }
        close(cliente); /* Cada conexão é fechada após uma resposta (Connection: close). */
    }
    close(servidor);
    return resultado;
}
