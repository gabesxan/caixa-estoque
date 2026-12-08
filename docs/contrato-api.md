# Contrato da API (fonte da verdade entre back-end e front-end)

- Servidor HTTP em C, padrão `http://127.0.0.1:8080`. O front chama `/api/...` pelo proxy do Vite.
- **Corpo das requisições**: `application/x-www-form-urlencoded` (ex.: `codigo=7891&quantidade=2`). Escolhido porque é fácil de ler em C sem biblioteca de JSON.
- **Respostas**: sempre JSON, `Content-Type: application/json; charset=utf-8`, com CORS liberado (`Access-Control-Allow-Origin: *`) e `OPTIONS` respondendo 204.
- **Dinheiro**: sempre inteiro em centavos (`preco_centavos: 499` = R$ 4,99).
- **Datas**: segundos Unix (`"data": 1765130000`).
- **Erro**: `{"erro": "mensagem em português", "codigo": "SEM_ESTOQUE"}`.

| Resultado (C)              | HTTP | `codigo` no JSON         |
|----------------------------|------|--------------------------|
| RES_OK                     | 200 (201 ao criar) | —          |
| RES_NAO_ENCONTRADO         | 404  | NAO_ENCONTRADO           |
| RES_DUPLICADO              | 409  | DUPLICADO                |
| RES_INVALIDO               | 400  | INVALIDO                 |
| RES_SEM_ESTOQUE            | 409  | SEM_ESTOQUE              |
| RES_EM_USO                 | 409  | EM_USO                   |
| RES_CARRINHO_VAZIO         | 409  | CARRINHO_VAZIO           |
| RES_PAGAMENTO_INSUFICIENTE | 402  | PAGAMENTO_INSUFICIENTE   |
| RES_SEM_MEMORIA            | 500  | SEM_MEMORIA              |
| RES_ERRO_ARQUIVO           | 500  | ERRO_ARQUIVO             |
| RES_PAGAMENTO_PENDENTE     | 409  | PAGAMENTO_PENDENTE       |
| RES_SEM_PAGAMENTO_PENDENTE | 409  | SEM_PAGAMENTO_PENDENTE   |
| RES_AGUARDANDO_ATENDENTE   | 409  | AGUARDANDO_ATENDENTE     |
| RES_EAN_INVALIDO           | 400  | EAN_INVALIDO             |
| rota inexistente           | 404  | ROTA_INEXISTENTE         |

**Código de barras (EAN):** um código com só dígitos e 8 ou 13 caracteres é EAN-8 ou EAN-13, e o dígito verificador tem de bater (`dv = (10 - soma % 10) % 10`, com pesos 3 e 1 alternados a partir do dígito da direita, sem contar o próprio dígito verificador). Se não bater, a resposta é `400 EAN_INVALIDO`, tanto no cadastro (`POST /api/produtos`) quanto ao incluir no carrinho (`POST /api/carrinho/itens`), que valida antes de buscar. Qualquer outro código de 1 a 31 letras ou dígitos ASCII (outros tamanhos, 12 ou 14 dígitos, letras) é código interno da loja e é aceito. Hífen, ponto, espaço e acentos não são aceitos (`400 INVALIDO`); o front usa a mesma regra. Zeros à esquerda fazem parte do código.

## Objetos

```jsonc
// Produto
// preco_centavos é preço de VENDA; custo_centavos é custo médio de COMPRA (0 = não informado).
// margem_bp = (preço − custo) × 10000 / preço, em pontos-base (4250 = 42,50%); null sem custo.
{ "codigo": "7891000100103", "nome": "Água mineral 500ml", "preco_centavos": 250,
  "quantidade": 40, "estoque_minimo": 10, "estoque_baixo": false,
  "custo_centavos": 155, "margem_bp": 3800, "restrito_idade": false }

// Carrinho
{ "itens": [ { "codigo": "7891000100103", "nome": "Água mineral 500ml",
               "preco_centavos": 250, "quantidade": 2, "subtotal_centavos": 500,
               "disponivel": 40, "restrito_idade": false, "liberado": false } ],
  "total_centavos": 500, "total_unidades": 2,
  "pendente_atendente": false,                         // há item +18 ainda não liberado
  "atendimento": null }                                // ou { "motivo": "ajuda"|"idade", "estado": "chamado" }

// Venda
{ "id": 1, "data": 1765130000, "forma": "dinheiro",
  "itens": [ { "codigo": "...", "nome": "...", "preco_centavos": 250, "quantidade": 2 } ],
  "total_centavos": 500, "recebido_centavos": 1000, "troco_centavos": 500,
  "troco_detalhado": [ { "valor_centavos": 500, "quantidade": 1 } ] }   // só valores com quantidade > 0

// Movimento
{ "tipo": "entrada", "codigo": "...", "nome": "...", "quantidade": 10, "data": 1765130000 }
// tipo: "cadastro" | "entrada" | "saida" | "venda" | "remocao" | "cancelamento" | "item_removido" | "pagamento_recusado" | "pagamento_desistido" | "atendente_chamado" | "atendente_liberado" | "inventario"
// E1/E2: todo Movimento também traz "motivo", "observacao", "saldo_anterior" e "saldo_novo" (null quando não se aplicam) — ver contrato-api-v3-estoque.md
```

## Rotas — Estoque

| Método | Rota | Corpo / query | Resposta |
|---|---|---|---|
| GET | `/api/produtos` | query `busca=` (nome ou código, sem diferenciar maiúsculas) e/ou `baixo=1` | `{"produtos": [Produto], "total": n}` |
| GET | `/api/produtos/:codigo` | — | `Produto` |
| POST | `/api/produtos` | `codigo, nome, preco_centavos, quantidade, estoque_minimo`, opcional `custo_centavos` (omitido = 0) e `restrito_idade=0\|1` (omitido = 0) | 201 `Produto` |
| PUT | `/api/produtos/:codigo` | `nome, preco_centavos, estoque_minimo`, opcional `custo_centavos` e `restrito_idade=0\|1` (omitidos = não mudam) | `Produto` |
| DELETE | `/api/produtos/:codigo` | — | `{"mensagem": "Produto removido"}` (409 EM_USO se está no carrinho) |
| POST | `/api/produtos/:codigo/entrada` | `quantidade`, opcional `custo_centavos` do lote | `Produto` (custo vira média ponderada: `(qtd_atual×custo_atual + qtd_entrada×custo_entrada) / (qtd_atual + qtd_entrada)`, arredondada metade para cima; se o custo atual for 0 ou não houver estoque anterior, adota o custo da entrada; sem custo na entrada, o custo não muda) |
| POST | `/api/produtos/:codigo/saida` | `quantidade`, `motivo` obrigatório (`avaria`\|`vencimento`\|`uso_interno`\|`outro`), opcional `observacao` (≤100 bytes, sem `;`/quebra) | `Produto` |
| POST | `/api/inventario` | `contagens` (`codigo:contagem,...`, 1–100), `motivo` (`erro_contagem`\|`perda_nao_registrada`\|`avaria`\|`outro`), opcional `observacao` | `{"inventario": {...}}` (ver contrato-api-v3-estoque.md) |
| GET | `/api/movimentacoes` | — | `{"movimentacoes": [Movimento]}` (mais recente primeiro, até 50) |
| GET | `/api/resumo` | — | `{"total_produtos", "produtos_estoque_baixo", "valor_estoque_centavos", "valor_estoque_custo_centavos", "produtos_sem_custo", "total_vendas", "faturamento_centavos", "gravacao_ok"}` |

`valor_estoque_centavos` continua sendo o valor a preço de VENDA. `valor_estoque_custo_centavos` soma custo × quantidade só dos produtos com custo informado; `produtos_sem_custo` conta os que estão fora dessa soma.

## Rotas — Caixa de autoatendimento

| Método | Rota | Corpo | Resposta |
|---|---|---|---|
| GET | `/api/carrinho` | — | `Carrinho` |
| POST | `/api/carrinho/itens` | `codigo`, `quantidade` (opcional, padrão 1) | `Carrinho` |
| PUT | `/api/carrinho/itens/:codigo` | `quantidade` (0 remove) | `Carrinho` |
| DELETE | `/api/carrinho/itens/:codigo` | — | `Carrinho` |
| DELETE | `/api/carrinho` | — (cancela a compra) | `Carrinho` vazio |
| POST | `/api/carrinho/pagamento` | `forma` (`dinheiro`\|`cartao`\|`pix`), `recebido_centavos` (obrigatório só no dinheiro) | dinheiro: 201 `Venda`; cartão/Pix: 202 `{"pagamento": Pagamento}` |
| GET | `/api/vendas` | — | `{"vendas": [Venda], "total": n}` (mais recente primeiro, até 20) |
| GET | `/api/pagamento` | — | `{"pagamento": Pagamento}` ou null |
| POST | `/api/pagamento/simular` | `resultado=aprovado`\|`recusado` | aprovado: 201 `Venda`; recusado: 200 `{"pagamento": Pagamento}` |
| DELETE | `/api/pagamento` | — | 200 `{"pagamento": null}`, preserva itens |
| POST | `/api/atendente/chamar` | `motivo=ajuda`\|`idade` | 200 `Carrinho` |
| POST | `/api/atendente/liberar` | — | 200 `Carrinho` (libera os +18 atuais e encerra o chamado) |

Na C4, todo pagamento é de demonstração e toda `Venda` inclui `"demonstracao": true`, inclusive ao listar vendas recuperadas. Estados, trava e formato do pagamento seguem [contrato-api-v2-caixa.md](contrato-api-v2-caixa.md), seção C4. O exemplo Pix é texto fixo inválido, sem cobrança real.

C3 — produto +18 e atendente (**simulação, sem login**; detalhes em [contrato-api-v2-caixa.md](contrato-api-v2-caixa.md), seção C3): `restrito_idade` é do produto (7ª coluna do CSV; arquivos de 5/6 colunas carregam com 0) e `liberado` é de cada item do carrinho, nunca do produto, para a liberação não passar ao próximo cliente. Pagar em dinheiro, ou pedir cartão/Pix, com item +18 não liberado → 409 `AGUARDANDO_ATENDENTE`. Item +18 novo entra `liberado=false`, mesmo depois de uma liberação; somar unidades a um item já liberado mantém a liberação. Itens livres sempre têm `liberado=false`. Chamar/liberar não mexem nos itens, por isso funcionam com pagamento pendente. Cancelar a compra ou concluir a venda encerra o chamado. Eventos: `atendente_chamado` (quantidade 0, sem código/nome; desde a E1/E2 o motivo `ajuda`/`idade` vai no campo `motivo`) e `atendente_liberado` (quantidade = unidades +18 liberadas naquela chamada).

Regras: o caixa tem **um carrinho só** (um totem). Um item não pode passar do estoque disponível. O estoque só baixa no pagamento.

Persistência: a memória é a fonte da verdade. Se qualquer gravação falhar, a operação e o status de sucesso são preservados e o objeto JSON inclui `"aviso": "Não foi possível salvar em disco; os dados ficam só na memória até a próxima gravação"`. Enquanto houver falha, outras respostas de sucesso também podem trazer esse campo. `GET /api/resumo` sempre inclui `"gravacao_ok": true|false`; uma gravação posterior bem-sucedida limpa o aviso. O Front-end deve exibir `aviso` em banner discreto e um selo no resumo quando `gravacao_ok=false`.

Vendas e eventos são recuperados no reinício. Por padrão ficam em `<arquivo_do_estoque>.vendas.csv` e `<arquivo_do_estoque>.movimentos.csv`; `argv[3]` permite escolher outro arquivo de vendas. A ordem de gravação é **vendas → estoque → movimentos**, priorizando o registro do pagamento. **Não é uma transação atômica entre os arquivos**: uma venda pode ser salva sem a baixa no CSV do estoque, ou o inverso. Não há reconciliação automática após queda nesse intervalo. No mesmo processo, vendas/eventos pendentes são tentados na próxima gravação ou no encerramento; se o processo encerrar antes da recuperação, dados que só estavam na memória podem se perder.

Cancelamento (`DELETE /api/carrinho`) registra `cancelamento`, com código/nome vazios e quantidade de unidades canceladas (0 se já vazio). Remover item por DELETE ou alterar sua quantidade para 0 registra `item_removido`, com a cópia do produto e quantidade retirada. Esses eventos não baixam o estoque. O log contém todo o histórico; a fila e a tela continuam mostrando só os 50 mais recentes.

Limite monetário: adicionar/alterar itens ou finalizar com total acima de `INT_MAX` centavos retorna `RES_INVALIDO` antes de modificar o estado; os cálculos usam `long long`, e a consulta do total satura em `INT_MAX` se uma alteração de preço ultrapassar o limite, evitando overflow de `int` com sinal (comportamento indefinido em C).
