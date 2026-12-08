# Contrato da API — inventário e motivo nas saídas (E1 e E2)

Complementa `contrato-api.md`. Mesmas convenções: corpo `x-www-form-urlencoded`, resposta JSON.
Decisão do CTO (2026-12-07), a partir da análise do Crivo aprovada pelo Gabriel. Visual em `direcao-visual-v2.md`.

## E2 — Saída com motivo obrigatório

`POST /api/produtos/:codigo/saida`

| Campo | Obrigatório | Regra |
|---|---|---|
| `quantidade` | sim | inteiro > 0, como hoje |
| `motivo` | **sim** | `avaria` \| `vencimento` \| `uso_interno` \| `outro` |
| `observacao` | não | até 100 bytes, sem `;`, sem quebra de linha |

Sem `motivo`, motivo desconhecido ou observação inválida → **400 `INVALIDO`**. Resposta de sucesso igual a hoje (`Produto`).

## Movimento (todas as rotas que devolvem movimentações)

```jsonc
{ "tipo": "saida", "codigo": "...", "nome": "...", "quantidade": 2, "data": 1765130000,
  "motivo": "avaria",          // null quando o tipo não tem motivo
  "observacao": "caixa amassada", // null quando não informada
  "saldo_anterior": 12, "saldo_novo": 10 } // só no tipo "inventario"; null nos demais
```

Tipo novo: `"inventario"` (ajuste de inventário). No inventário, `quantidade` é a **diferença com sinal** (`contagem − saldo_anterior`, pode ser negativa).

O motivo e a observação também vão para o log de movimentos em disco (C2) e voltam ao reiniciar. Linhas antigas do log sem esses campos continuam válidas (motivo/observação nulos).

## E1 — Inventário

`POST /api/inventario`

| Campo | Obrigatório | Regra |
|---|---|---|
| `contagens` | sim | `codigo:contagem` separados por vírgula, ex.: `7894900011517:30,7891000325858:12`. 1 a 100 itens, sem código repetido, contagem inteira de 0 a `QUANTIDADE_MAXIMA` |
| `motivo` | sim | `erro_contagem` \| `perda_nao_registrada` \| `avaria` \| `outro` |
| `observacao` | não | mesma regra da saída |

Regras:
1. **Valida tudo antes de mudar qualquer coisa**: formato, códigos existentes (senão 404 `NAO_ENCONTRADO`), repetidos e limites (400 `INVALIDO`). Se um item falhar, nenhum produto muda.
2. Com pagamento pendente (C4), **409 `PAGAMENTO_PENDENTE`** — o inventário mexe em quantidades que o carrinho usa.
3. Se a contagem for menor que a quantidade de um produto que está no carrinho, o ajuste vale mesmo assim; a reconferência do `caixa_finalizar` impede vender o que não existe.
4. Para cada item com diferença ≠ 0: `quantidade = contagem` e um movimento `inventario` com motivo, observação, saldo anterior e novo. Item com diferença 0 só conta como conferido.
5. Salva o CSV do estoque e o log de eventos como as outras alterações (aviso de gravação da C2 vale aqui).

Resposta **200**:

```jsonc
{ "inventario": {
    "conferidos": 3, "ajustados": 2, "motivo": "erro_contagem", "observacao": null,
    "itens": [
      { "codigo": "7894900011517", "nome": "Coca-Cola 2L", "saldo_anterior": 24, "contagem": 30, "diferenca": 6 },
      { "codigo": "7891000325858", "nome": "Leite em Pó Ninho Integral 380g", "saldo_anterior": 12, "contagem": 12, "diferenca": 0 }
    ] } }
```

Estrutura de dados sugerida (didática): um **vetor** de `struct { Produto *produto; int contagem; int saldo_anterior; }` alocado com `malloc` para os itens pedidos — primeiro preenchido e validado inteiro (passo 1), depois percorrido para aplicar (passo 4). Mostra o padrão "validar tudo, depois aplicar".

## Aplicado na API (E12, Back-end)

- Log de movimentos em disco: `M;id;tipo;data;quantidade;codigo;nome;motivo;observacao;saldo_anterior;saldo_novo` (motivo em texto, vazio = nenhum). Linhas antigas de 7 campos continuam válidas, com motivo e observação nulos. Só `inventario` aceita quantidade negativa.
- `observacao` vazia (`observacao=`) é tratada como não informada (`null`). O limite de 100 é em **bytes** (acento em UTF-8 conta 2).
- Ordem das checagens no inventário: pagamento pendente (409) → campos (400) → lista item a item (o primeiro erro decide entre 400 e 404). Em qualquer erro nada muda.
- Os itens da resposta vêm na ordem enviada; o repetido é detectado comparando o endereço do nó do estoque.
- `atendente_chamado` usa o mesmo campo `motivo` (`ajuda` | `idade`).
- Pendente no web: `darSaida` (`services/api.ts`) ainda não envia `motivo`; contra a API real a saída devolve 400 até o Front-end ligar o campo.
