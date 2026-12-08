# Contrato da API — melhorias do caixa (C3 e C4)

Complementa `contrato-api.md`. Mesmas convenções: corpo `x-www-form-urlencoded`, resposta JSON, dinheiro em centavos.
Decisão do CTO (2026-12-07), a partir da análise do Crivo aprovada pelo Gabriel.

## C4 — Pagamento simulado com estados

Todo pagamento é **de demonstração**. Máquina de estados do pagamento (um por carrinho):

```mermaid
stateDiagram-v2
    [*] --> NENHUM
    NENHUM --> PENDENTE: POST /api/carrinho/pagamento (cartao|pix)
    NENHUM --> [*]: POST /api/carrinho/pagamento (dinheiro) → venda
    PENDENTE --> NENHUM: POST /api/pagamento/simular resultado=aprovado → venda
    PENDENTE --> RECUSADO: POST /api/pagamento/simular resultado=recusado
    PENDENTE --> NENHUM: DELETE /api/pagamento (desistir)
    RECUSADO --> PENDENTE: POST /api/carrinho/pagamento (tentar de novo ou outra forma)
    RECUSADO --> NENHUM: DELETE /api/pagamento
```

| Método | Rota | Corpo | Resposta |
|---|---|---|---|
| POST | `/api/carrinho/pagamento` | `forma=dinheiro`, `recebido_centavos` | **201** `Venda` (como hoje) |
| POST | `/api/carrinho/pagamento` | `forma=cartao` ou `forma=pix` | **202** `{"pagamento": Pagamento}` com estado `pendente` |
| GET | `/api/pagamento` | — | `{"pagamento": Pagamento}` ou `{"pagamento": null}` |
| POST | `/api/pagamento/simular` | `resultado=aprovado` | **201** `Venda` (finaliza com `caixa_finalizar`, estado volta a nenhum) |
| POST | `/api/pagamento/simular` | `resultado=recusado` | 200 `{"pagamento": Pagamento}` com estado `recusado` |
| DELETE | `/api/pagamento` | — | 200 `{"pagamento": null}` (carrinho continua com os itens) |

```jsonc
// Pagamento
{ "forma": "pix", "estado": "pendente",        // "pendente" | "recusado"
  "total_centavos": 1049, "tentativas": 1,
  "pix_copia_cola": "00020126...BIPDEMO" }     // só no pix; texto fixo de exemplo, NÃO é Pix válido
// Venda ganha: "demonstracao": true
```

Regras:
- Com pagamento **pendente**, o carrinho fica travado: incluir, alterar, remover item ou cancelar compra → **409 `PAGAMENTO_PENDENTE`** ("Tem um pagamento em andamento"). Com **recusado**, o carrinho destrava.
- `simular` sem pagamento pendente → 409 `SEM_PAGAMENTO_PENDENTE`.
- Na aprovação, as regras do `caixa_finalizar` continuam (estoque é reconferido; se falhar, o erro volta e o pagamento fica `recusado`).
- Erros novos: `PAGAMENTO_PENDENTE` (409), `SEM_PAGAMENTO_PENDENTE` (409).

## C3 — Atendente e produto +18

- `Produto` ganha `"restrito_idade": true|false`. Cadastro e edição aceitam `restrito_idade=0|1` (padrão 0). No CSV vira a 7ª coluna (`0`/`1`), depois de `custo_centavos` (E3). Arquivos com 5 ou 6 colunas continuam carregando (restrito = 0).
- `Carrinho` ganha:

```jsonc
{ "itens": [ { ..., "restrito_idade": true, "liberado": false } ],
  "pendente_atendente": true,                       // há item +18 não liberado
  "atendimento": { "motivo": "idade", "estado": "chamado" } }  // ou null; motivo "ajuda" | "idade"
```

| Método | Rota | Corpo | Resposta |
|---|---|---|---|
| POST | `/api/atendente/chamar` | `motivo=ajuda` ou `motivo=idade` | 200 `Carrinho` |
| POST | `/api/atendente/liberar` | — | 200 `Carrinho` (libera todos os itens +18 atuais e encerra o chamado) |

Regras:
- Pagar com item +18 não liberado → **409 `AGUARDANDO_ATENDENTE`** ("Tem item +18 no cupom — chame o atendente").
- Item +18 incluído **depois** de uma liberação entra como `liberado: false`.
- `liberar` sem chamado aberto também funciona (atendente passou por perto). Não há login: é **simulação**, documentada assim.
- Cancelar a compra encerra o chamado.
- Erro novo: `AGUARDANDO_ATENDENTE` (409).

Aplicado na API (C3, Back-end):
- `restrito_idade` aceita só `0` ou `1` no formulário (`true`, `2` etc. → 400 `INVALIDO`); na edição, omitido mantém o valor atual.
- `liberado` mora no `ItemCarrinho`; itens livres saem sempre `liberado: false`. Somar unidades a um +18 já liberado mantém a liberação (a pessoa já foi conferida); item +18 **novo** entra bloqueado.
- Marcar como +18 um produto que já está no carrinho bloqueia o pagamento na hora (o item aponta para o nó do estoque).
- A regra fica no model (`caixa_finalizar` e `pagamento_solicitar`), então vale para dinheiro, cartão e Pix.
- Concluir a venda também encerra o chamado (o carrinho é esvaziado).
- Histórico: `atendente_chamado` (quantidade 0) e `atendente_liberado` (quantidade = unidades +18 liberadas). O motivo do chamado não vai ao log; ele ganha campo `motivo` na E1/E2.
