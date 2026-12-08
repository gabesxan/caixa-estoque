/* view_json.c — VIEW do MVC: transforma dados do model em JSON.
 *
 * Papel no MVC: é a última camada antes da rede. Recebe os dados do model e
 * escreve texto JSON num Texto (buffer dinâmico). Não decide regra de negócio
 * e não altera nada: só LÊ os modelos. Por isso as funções recebem ponteiros
 * "const" (somente leitura) para os dados do model.
 *
 * Como escrevemos JSON sem biblioteca: é só texto. Cada função anexa pedaços
 * (chaves, nomes de campos, valores) no buffer, com texto_anexar e
 * texto_formatar. Strings vindas do usuário passam por texto_anexar_json_string,
 * que escapa aspas e barras, para não quebrar o JSON. */
#include "view_json.h"

/* Escreve os campos comuns de produto e item: codigo, nome, preço e quantidade.
 * Usada por produtos, itens do carrinho e itens de venda, para manter o mesmo
 * formato em todos os lugares. Não devolve valor. */
static void identidade(Texto *texto, const char *codigo, const char *nome, int preco, int quantidade)
{
    texto_anexar(texto, "\"codigo\":");
    texto_anexar_json_string(texto, codigo); /* Coloca aspas e escapa o texto. */
    texto_anexar(texto, ",\"nome\":");
    texto_anexar_json_string(texto, nome);
    texto_formatar(texto, ",\"preco_centavos\":%d,\"quantidade\":%d", preco, quantidade);
}

/* Anexa uma string JSON (com aspas e escape) ou a palavra null se for NULL. */
static void anexar_texto_ou_null(Texto *texto, const char *valor)
{
    if (valor == NULL) texto_anexar(texto, "null");
    else texto_anexar_json_string(texto, valor);
}

/* Escreve um produto como objeto JSON, com o campo "estoque_baixo" (true/false)
 * calculado pelo model. Não devolve valor. */
void view_produto(Texto *texto, const Produto *produto)
{
    texto_anexar(texto, "{");
    identidade(texto, produto->codigo, produto->nome, produto->preco_centavos, produto->quantidade);
    /* Operador ?: escolhe a palavra "true" ou "false" para o JSON. */
    texto_formatar(texto, ",\"estoque_minimo\":%d,\"estoque_baixo\":%s",
                   produto->estoque_minimo, produto_estoque_baixo(produto) ? "true" : "false");
    texto_formatar(texto, ",\"custo_centavos\":%d", produto->custo_centavos);
    texto_formatar(texto, ",\"restrito_idade\":%s", produto->restrito_idade ? "true" : "false");
    /* Margem em PONTOS-BASE (1 bp = 0,01%): 4250 significa 42,50%.
     * Fórmula: (preço - custo) x 10000 / preço. Sem custo informado a margem é
     * null, porque calcular com custo 0 daria 100% e enganaria quem lê.
     * Usamos long long porque o produto da conta pode passar de int. */
    if (produto->custo_centavos > 0) {
        long long margem = ((long long)produto->preco_centavos - produto->custo_centavos)
                         * 10000LL / produto->preco_centavos;
        texto_formatar(texto, ",\"margem_bp\":%lld", margem);
    } else {
        texto_anexar(texto, ",\"margem_bp\":null");
    }
    texto_anexar(texto, "}");
}

/* Escreve o carrinho inteiro: a lista de itens e os totais. Cada item mostra o
 * subtotal (preço x quantidade) e "disponivel", o estoque atual do produto,
 * para o front saber se pode aumentar a quantidade. Não devolve valor. */
void view_carrinho(Texto *texto, const Carrinho *carrinho)
{
    texto_anexar(texto, "{\"itens\":[");
    int primeiro = 1; /* Controla a vírgula: não põe antes do primeiro item. */
    /* A lista do carrinho é percorrida do início ao fim com um ponteiro. */
    for (const ItemCarrinho *item = carrinho->inicio; item != NULL; item = item->proximo) {
        texto_anexar(texto, primeiro ? "{" : ",{");
        primeiro = 0;
        const Produto *produto = item->produto; /* Endereço emprestado do estoque. */
        identidade(texto, produto->codigo, produto->nome, produto->preco_centavos, item->quantidade);
        /* (long long) antes da multiplicação: preço x quantidade pode passar de int. */
        texto_formatar(texto, ",\"subtotal_centavos\":%lld,\"disponivel\":%d",
                       (long long)produto->preco_centavos * item->quantidade, produto->quantidade);
        /* restrito_idade vem do PRODUTO; liberado vem do ITEM (conferência desta compra).
         * Item livre sempre mostra liberado=false: não há nada a liberar. */
        texto_formatar(texto, ",\"restrito_idade\":%s,\"liberado\":%s}",
                       produto->restrito_idade ? "true" : "false",
                       produto->restrito_idade && item->liberado ? "true" : "false");
    }
    texto_formatar(texto, "],\"total_centavos\":%d,\"total_unidades\":%d,\"pendente_atendente\":%s",
                   carrinho_total_centavos(carrinho), carrinho_total_unidades(carrinho),
                   carrinho_pendente_atendente(carrinho) ? "true" : "false");
    /* Sem chamado aberto, "atendimento" é null; com chamado, o único estado é "chamado". */
    const char *motivo = chamado_texto(carrinho->chamado);
    if (motivo == NULL) {
        texto_anexar(texto, ",\"atendimento\":null}");
    } else {
        texto_formatar(texto, ",\"atendimento\":{\"motivo\":\"%s\",\"estado\":\"chamado\"}}", motivo);
    }
}

/* Escreve uma venda já fechada: forma, itens, valores e o troco separado em
 * notas e moedas. Só aparecem as denominações usadas no troco (quantidade > 0). */
void view_venda(Texto *texto, const Venda *venda)
{
    texto_formatar(texto, "{\"demonstracao\":true,\"id\":%d,\"data\":%lld,\"forma\":", venda->id, (long long)venda->data);
    texto_anexar_json_string(texto, forma_pagamento_texto(venda->forma));
    texto_anexar(texto, ",\"itens\":[");
    /* Itens da venda: "venda->itens" é um vetor dinâmico (posição = índice). */
    for (int i = 0; i < venda->qtd_itens; ++i) {
        const ItemVenda *item = &venda->itens[i]; /* Posição do vetor pertencente à venda. */
        texto_anexar(texto, i == 0 ? "{" : ",{");
        identidade(texto, item->codigo, item->nome, item->preco_centavos, item->quantidade);
        texto_anexar(texto, "}");
    }
    texto_formatar(texto, "],\"total_centavos\":%d,\"recebido_centavos\":%d,"
                   "\"troco_centavos\":%d,\"troco_detalhado\":[", venda->total_centavos,
                   venda->recebido_centavos, venda->troco_centavos);
    /* O troco é decomposto em cédulas/moedas pelo model (algoritmo guloso).
     * "quantidades[i]" diz quantas unidades de VALORES_TROCO[i] entram no troco. */
    int quantidades[QTD_VALORES_TROCO];
    troco_decompor(venda->troco_centavos, quantidades);
    int primeiro = 1;
    for (int i = 0; i < QTD_VALORES_TROCO; ++i) {
        if (quantidades[i] == 0) continue; /* Não mostra denominações não usadas. */
        texto_formatar(texto, "%s{\"valor_centavos\":%d,\"quantidade\":%d}",
                       primeiro ? "" : ",", VALORES_TROCO[i], quantidades[i]);
        primeiro = 0;
    }
    texto_anexar(texto, "]}");
}

/* Serializa máquina de pagamento recebida; não chama nenhum serviço externo. */
void view_pagamento(Texto *texto, const Pagamento *pagamento)
{
    if (pagamento->estado == PAGAMENTO_NENHUM) {
        texto_anexar(texto, "{\"pagamento\":null}");
        return;
    }
    texto_anexar(texto, "{\"pagamento\":{\"forma\":");
    texto_anexar_json_string(texto, forma_pagamento_texto(pagamento->forma));
    texto_formatar(texto, ",\"estado\":\"%s\",\"total_centavos\":%d,\"tentativas\":%d",
                   pagamento->estado == PAGAMENTO_PENDENTE ? "pendente" : "recusado",
                   pagamento->total_centavos, pagamento->tentativas);
    if (pagamento->forma == PAGAMENTO_PIX) {
        /* Texto propositalmente inválido: não contém cobrança ou chave real. */
        texto_anexar(texto, ",\"pix_copia_cola\":\"00020126...BIPDEMO\"");
    }
    texto_anexar(texto, "}}");
}

/* Escreve uma movimentação do estoque (cadastro, entrada, saída, venda ou
 * remoção). Recebe um ponteiro para o registro guardado na fila; só lê,
 * não altera a fila. */
void view_movimento(Texto *texto, const Movimento *movimento)
{
    texto_anexar(texto, "{\"tipo\":");
    texto_anexar_json_string(texto, tipo_movimento_texto(movimento->tipo));
    texto_anexar(texto, ",\"codigo\":");
    texto_anexar_json_string(texto, movimento->codigo);
    texto_anexar(texto, ",\"nome\":");
    texto_anexar_json_string(texto, movimento->nome);
    texto_formatar(texto, ",\"quantidade\":%d,\"data\":%lld", movimento->quantidade, (long long)movimento->data);
    /* E1/E2: campos sem valor saem como null (nunca omitidos), para o front
     * sempre encontrar as mesmas chaves. */
    texto_anexar(texto, ",\"motivo\":");
    anexar_texto_ou_null(texto, motivo_texto(movimento->motivo));
    texto_anexar(texto, ",\"observacao\":");
    anexar_texto_ou_null(texto, movimento->observacao[0] != '\0' ? movimento->observacao : NULL);
    if (movimento->tipo == MOV_INVENTARIO) {
        texto_formatar(texto, ",\"saldo_anterior\":%d,\"saldo_novo\":%d}",
                       movimento->saldo_anterior, movimento->saldo_novo);
    } else {
        texto_anexar(texto, ",\"saldo_anterior\":null,\"saldo_novo\":null}");
    }
}

/* Escreve {"inventario": {...}} depois de aplicado. "saldo_anterior" é a foto
 * tirada no passo 1; a diferença tem sinal (negativa = faltou mercadoria). */
void view_inventario(Texto *texto, const Inventario *inventario, MotivoMovimento motivo, const char *observacao)
{
    texto_formatar(texto, "{\"inventario\":{\"conferidos\":%d,\"ajustados\":%d,\"motivo\":",
                   inventario->quantidade, inventario_ajustes(inventario));
    anexar_texto_ou_null(texto, motivo_texto(motivo));
    texto_anexar(texto, ",\"observacao\":");
    anexar_texto_ou_null(texto, observacao[0] != '\0' ? observacao : NULL);
    texto_anexar(texto, ",\"itens\":[");
    /* Percorre o VETOR por índice (não é lista ligada: não há "proximo"). */
    for (int i = 0; i < inventario->quantidade; ++i) {
        const ItemInventario *item = &inventario->itens[i];
        texto_anexar(texto, i == 0 ? "{\"codigo\":" : ",{\"codigo\":");
        texto_anexar_json_string(texto, item->produto->codigo);
        texto_anexar(texto, ",\"nome\":");
        texto_anexar_json_string(texto, item->produto->nome);
        texto_formatar(texto, ",\"saldo_anterior\":%d,\"contagem\":%d,\"diferenca\":%d}",
                       item->saldo_anterior, item->contagem, inventario_diferenca(item));
    }
    texto_anexar(texto, "]}}");
}

/* Escreve o resumo do sistema. Os números são calculados pelo model: a view
 * só pega os valores e formata. "contexto" é lido apenas. */
void view_resumo(Texto *texto, const Contexto *contexto)
{
    /* "valor_estoque_centavos" é a soma a PREÇO DE VENDA (quanto o estoque
     * renderia no caixa). "valor_estoque_custo_centavos" é a soma a CUSTO, só
     * dos produtos com custo informado; "produtos_sem_custo" diz quantos ficaram
     * de fora, para a tela não parecer completa quando não é. */
    texto_formatar(texto, "{\"total_produtos\":%d,\"produtos_estoque_baixo\":%d,"
                   "\"valor_estoque_centavos\":%lld,\"valor_estoque_custo_centavos\":%lld,"
                   "\"produtos_sem_custo\":%d,\"total_vendas\":%d,\"faturamento_centavos\":%lld,"
                   "\"gravacao_ok\":%s}",
                   contexto->estoque.tamanho, estoque_contar_baixo(&contexto->estoque),
                   estoque_valor_total(&contexto->estoque), estoque_valor_custo(&contexto->estoque),
                   estoque_contar_sem_custo(&contexto->estoque), contexto->vendas.tamanho,
                   pilha_total_vendido(&contexto->vendas), contexto->gravacao_ok ? "true" : "false");
}

/* Acrescenta aviso a um objeto JSON de sucesso já fechado, sem alterar seu status. */
void view_aviso_gravacao(Texto *texto)
{
    if (texto->erro || texto->tamanho == 0 || texto->dados[texto->tamanho - 1] != '}') return;
    texto->dados[--texto->tamanho] = '\0'; /* Reabre somente o objeto externo. */
    texto_anexar(texto, ",\"aviso\":");
    texto_anexar_json_string(texto, "Não foi possível salvar em disco; os dados ficam só na memória até a próxima gravação");
    texto_anexar(texto, "}");
}

/* Troca a resposta por um erro JSON: {"erro": "mensagem", "codigo": "CODIGO"}.
 * Antes de escrever, libera o corpo anterior, porque pode ter restos de uma
 * resposta parcial. "status" é o código HTTP (400, 404...). Não devolve valor. */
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

/* Traduz um Resultado do model em status HTTP + código de erro, conforme a
 * tabela do contrato da API. É o único lugar que faz essa conversão, para o
 * mesmo erro ter sempre o mesmo status. "default" cobre valores desconhecidos
 * e SEM_MEMORIA. Não devolve valor. */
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
    case RES_PAGAMENTO_PENDENTE: status = 409; codigo = "PAGAMENTO_PENDENTE"; break;
    case RES_SEM_PAGAMENTO_PENDENTE: status = 409; codigo = "SEM_PAGAMENTO_PENDENTE"; break;
    case RES_EAN_INVALIDO: status = 400; codigo = "EAN_INVALIDO"; break;
    case RES_AGUARDANDO_ATENDENTE: status = 409; codigo = "AGUARDANDO_ATENDENTE"; break;
    case RES_SEM_MEMORIA: default: status = 500; codigo = "SEM_MEMORIA"; break;
    }
    view_erro_http(resposta, status, codigo, resultado_mensagem(resultado));
}
