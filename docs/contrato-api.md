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
| RES_EAN_INVALIDO           | 400  | EAN_INVALIDO             |
| rota inexistente           | 404  | ROTA_INEXISTENTE         |

**Código de barras (EAN):** um código com só dígitos e 8 ou 13 caracteres é EAN-8 ou EAN-13, e o dígito verificador tem de bater (`dv = (10 - soma % 10) % 10`, com pesos 3 e 1 alternados a partir do dígito da direita, sem contar o próprio dígito verificador). Se não bater, a resposta é `400 EAN_INVALIDO`, tanto no cadastro (`POST /api/produtos`) quanto ao incluir no carrinho (`POST /api/carrinho/itens`), que valida antes de buscar. Qualquer outro código (letras, outros tamanhos, 12 ou 14 dígitos) é código interno da loja e é aceito. Zeros à esquerda fazem parte do código.

## Objetos

```jsonc
// Produto
{ "codigo": "7891000100103", "nome": "Água mineral 500ml", "preco_centavos": 250,
  "quantidade": 40, "estoque_minimo": 10, "estoque_baixo": false }

// Carrinho
{ "itens": [ { "codigo": "7891000100103", "nome": "Água mineral 500ml",
               "preco_centavos": 250, "quantidade": 2, "subtotal_centavos": 500,
               "disponivel": 40 } ],
  "total_centavos": 500, "total_unidades": 2 }

// Venda
{ "id": 1, "data": 1765130000, "forma": "dinheiro",
  "itens": [ { "codigo": "...", "nome": "...", "preco_centavos": 250, "quantidade": 2 } ],
  "total_centavos": 500, "recebido_centavos": 1000, "troco_centavos": 500,
  "troco_detalhado": [ { "valor_centavos": 500, "quantidade": 1 } ] }   // só valores com quantidade > 0

// Movimento
{ "tipo": "entrada", "codigo": "...", "nome": "...", "quantidade": 10, "data": 1765130000 }
// tipo: "cadastro" | "entrada" | "saida" | "venda" | "remocao"
```

## Rotas — Estoque

| Método | Rota | Corpo / query | Resposta |
|---|---|---|---|
| GET | `/api/produtos` | query `busca=` (nome ou código, sem diferenciar maiúsculas) e/ou `baixo=1` | `{"produtos": [Produto], "total": n}` |
| GET | `/api/produtos/:codigo` | — | `Produto` |
| POST | `/api/produtos` | `codigo, nome, preco_centavos, quantidade, estoque_minimo` | 201 `Produto` |
| PUT | `/api/produtos/:codigo` | `nome, preco_centavos, estoque_minimo` | `Produto` |
| DELETE | `/api/produtos/:codigo` | — | `{"mensagem": "Produto removido"}` (409 EM_USO se está no carrinho) |
| POST | `/api/produtos/:codigo/entrada` | `quantidade` | `Produto` |
| POST | `/api/produtos/:codigo/saida` | `quantidade` | `Produto` |
| GET | `/api/movimentacoes` | — | `{"movimentacoes": [Movimento]}` (mais recente primeiro, até 50) |
| GET | `/api/resumo` | — | `{"total_produtos", "produtos_estoque_baixo", "valor_estoque_centavos", "total_vendas", "faturamento_centavos"}` |

## Rotas — Caixa de autoatendimento

| Método | Rota | Corpo | Resposta |
|---|---|---|---|
| GET | `/api/carrinho` | — | `Carrinho` |
| POST | `/api/carrinho/itens` | `codigo`, `quantidade` (opcional, padrão 1) | `Carrinho` |
| PUT | `/api/carrinho/itens/:codigo` | `quantidade` (0 remove) | `Carrinho` |
| DELETE | `/api/carrinho/itens/:codigo` | — | `Carrinho` |
| DELETE | `/api/carrinho` | — (cancela a compra) | `Carrinho` vazio |
| POST | `/api/carrinho/pagamento` | `forma` (`dinheiro`\|`cartao`\|`pix`), `recebido_centavos` (obrigatório só no dinheiro) | 201 `Venda` |
| GET | `/api/vendas` | — | `{"vendas": [Venda], "total": n}` (mais recente primeiro, até 20) |

Regras: o caixa tem **um carrinho só** (um totem). Um item não pode passar do estoque disponível. O estoque só baixa no pagamento.

Persistência: a memória é a fonte da verdade; se salvar o CSV falhar, a operação e sua resposta de sucesso são preservadas, um aviso vai para stderr e a próxima alteração ou o encerramento tenta salvar novamente.

Limite monetário: adicionar/alterar itens ou finalizar com total acima de `INT_MAX` centavos retorna `RES_INVALIDO` antes de modificar o estado; os cálculos usam `long long`, e a consulta do total satura em `INT_MAX` se uma alteração de preço ultrapassar o limite, evitando overflow de `int` com sinal (comportamento indefinido em C).
