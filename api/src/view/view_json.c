/* view_json.c — VIEW do MVC: converte dados do model em JSON escapado.
 * Cada texto pertence à Resposta; modelos são somente consultados. */
#include "view_json.h"

/* Anexa campos comuns de produto/item ao texto; recebe cópias ou referências. */
static void identidade(Texto *texto, const char *codigo, const char *nome, int preco, int quantidade)
{
    texto_anexar(texto, "\"codigo\":");
    texto_anexar_json_string(texto, codigo);
    texto_anexar(texto, ",\"nome\":");
    texto_anexar_json_string(texto, nome);
    texto_formatar(texto, ",\"preco_centavos\":%d,\"quantidade\":%d", preco, quantidade);
}

/* Serializa produto recebido no buffer, incluindo alerta booleano; sem retorno. */
void view_produto(Texto *texto, const Produto *produto)
{
    texto_anexar(texto, "{");
    identidade(texto, produto->codigo, produto->nome, produto->preco_centavos, produto->quantidade);
    texto_formatar(texto, ",\"estoque_minimo\":%d,\"estoque_baixo\":%s}",
                   produto->estoque_minimo, produto_estoque_baixo(produto) ? "true" : "false");
}

/* Serializa carrinho recebido com preços atuais e totais; sem retorno. */
void view_carrinho(Texto *texto, const Carrinho *carrinho)
{
    texto_anexar(texto, "{\"itens\":[");
    int primeiro = 1;
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        texto_anexar(texto, primeiro ? "{" : ",{");
        primeiro = 0;
        const Produto *produto = item->produto; /* Endereço emprestado do estoque. */
        identidade(texto, produto->codigo, produto->nome, produto->preco_centavos, item->quantidade);
        texto_formatar(texto, ",\"subtotal_centavos\":%lld,\"disponivel\":%d}",
                       (long long)produto->preco_centavos * item->quantidade, produto->quantidade);
    }
    texto_formatar(texto, "],\"total_centavos\":%d,\"total_unidades\":%d}",
                   carrinho_total_centavos(carrinho), carrinho_total_unidades(carrinho));
}

/* Serializa venda histórica e somente denominações usadas no troco; sem retorno. */
void view_venda(Texto *texto, const Venda *venda)
{
    texto_formatar(texto, "{\"id\":%d,\"data\":%lld,\"forma\":", venda->id, (long long)venda->data);
    texto_anexar_json_string(texto, forma_pagamento_texto(venda->forma));
    texto_anexar(texto, ",\"itens\":[");
    for (int i = 0; i < venda->qtd_itens; ++i) {
        const ItemVenda *item = &venda->itens[i]; /* Posição do vetor pertencente à venda. */
        texto_anexar(texto, i == 0 ? "{" : ",{");
        identidade(texto, item->codigo, item->nome, item->preco_centavos, item->quantidade);
        texto_anexar(texto, "}");
    }
    texto_formatar(texto, "],\"total_centavos\":%d,\"recebido_centavos\":%d,"
                   "\"troco_centavos\":%d,\"troco_detalhado\":[", venda->total_centavos,
                   venda->recebido_centavos, venda->troco_centavos);
    int quantidades[QTD_VALORES_TROCO];
    troco_decompor(venda->troco_centavos, quantidades);
    int primeiro = 1;
    for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
        if (quantidades[i] == 0) continue;
        texto_formatar(texto, "%s{\"valor_centavos\":%d,\"quantidade\":%d}",
                       primeiro ? "" : ",", VALORES_TROCO[i], quantidades[i]);
        primeiro = 0;
    }
    texto_anexar(texto, "]}");
}

/* Serializa cópia de movimento recebida no buffer; sem retorno. */
void view_movimento(Texto *texto, const Movimento *movimento)
{
    texto_anexar(texto, "{\"tipo\":");
    texto_anexar_json_string(texto, tipo_movimento_texto(movimento->tipo));
    texto_anexar(texto, ",\"codigo\":");
    texto_anexar_json_string(texto, movimento->codigo);
    texto_anexar(texto, ",\"nome\":");
    texto_anexar_json_string(texto, movimento->nome);
    texto_formatar(texto, ",\"quantidade\":%d,\"data\":%lld}", movimento->quantidade, (long long)movimento->data);
}

/* Consulta contexto recebido e escreve indicadores agregados; sem retorno. */
void view_resumo(Texto *texto, const Contexto *contexto)
{
    texto_formatar(texto, "{\"total_produtos\":%d,\"produtos_estoque_baixo\":%d,"
                   "\"valor_estoque_centavos\":%lld,\"total_vendas\":%d,\"faturamento_centavos\":%lld}",
                   contexto->estoque.tamanho, estoque_contar_baixo(&contexto->estoque),
                   estoque_valor_total(&contexto->estoque), contexto->vendas.tamanho,
                   pilha_total_vendido(&contexto->vendas));
}

/* Substitui corpo/status pelo erro recebido; usa escape para código e mensagem. */
void view_erro_http(Resposta *resposta, int status, const char *codigo, const char *mensagem)
{
    texto_liberar(&resposta->corpo);
    resposta->status = status;
    texto_anexar(&resposta->corpo, "{\"erro\":");
    texto_anexar_json_string(&resposta->corpo, mensagem);
    texto_anexar(&resposta->corpo, ",\"codigo\":");
    texto_anexar_json_string(&resposta->corpo, codigo);
    texto_anexar(&resposta->corpo, "}");
}

/* Traduz resultado de domínio segundo a tabela do contrato; sem retorno. */
void view_erro(Resposta *resposta, Resultado resultado)
{
    int status;
    const char *codigo;
    switch (resultado) {
    case RES_OK: status = 200; codigo = "OK"; break;
    case RES_NAO_ENCONTRADO: status = 404; codigo = "NAO_ENCONTRADO"; break;
    case RES_DUPLICADO: status = 409; codigo = "DUPLICADO"; break;
    case RES_INVALIDO: status = 400; codigo = "INVALIDO"; break;
    case RES_SEM_ESTOQUE: status = 409; codigo = "SEM_ESTOQUE"; break;
    case RES_EM_USO: status = 409; codigo = "EM_USO"; break;
    case RES_CARRINHO_VAZIO: status = 409; codigo = "CARRINHO_VAZIO"; break;
    case RES_PAGAMENTO_INSUFICIENTE: status = 402; codigo = "PAGAMENTO_INSUFICIENTE"; break;
    case RES_ERRO_ARQUIVO: status = 500; codigo = "ERRO_ARQUIVO"; break;
    case RES_SEM_MEMORIA: default: status = 500; codigo = "SEM_MEMORIA"; break;
    }
    view_erro_http(resposta, status, codigo, resultado_mensagem(resultado));
}
