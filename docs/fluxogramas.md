# Fluxogramas do Bip!

Os diagramas estão em Mermaid: o GitHub e o VS Code (com a extensão de pré-visualização de Markdown) desenham direto. As capturas de tela das telas reais ficam em [`docs/imagens/`](imagens/).

## 1. Arquitetura MVC (visão geral)

O mesmo padrão aparece nos dois lados: na API em C e no front em React.

```mermaid
flowchart LR
    subgraph Front["Front-end (React)"]
      direction TB
      FV["View<br/>views/pages e components<br/>(só desenha)"]
      FC["Controller<br/>controllers/useCaixa, useEstoque<br/>(estado e ações)"]
      FS["Service<br/>services/api.ts<br/>(único lugar com fetch)"]
      FM["Model<br/>models/<br/>(tipos e funções puras)"]
      FV -- "clique" --> FC
      FC -- "estado novo" --> FV
      FC --> FS
      FC --> FM
    end

    subgraph API["API em C"]
      direction TB
      HS["http/servidor.c<br/>(socket, lê e escreve HTTP)"]
      RT["http/roteador.c<br/>(tabela de rotas com<br/>ponteiro para função)"]
      CT["Controller<br/>controller_caixa.c<br/>controller_estoque.c"]
      MD["Model<br/>produto, carrinho, venda,<br/>movimentacao, caixa, persistencia"]
      VW["View<br/>view_json.c + texto.c<br/>(monta o JSON)"]
      HS --> RT --> CT
      CT --> MD
      CT --> VW
      VW --> HS
    end

    FS -- "HTTP /api/...<br/>form-urlencoded" --> HS
    HS -- "JSON" --> FS
    MD <--> CSV[("data/produtos.csv")]
```

![Arquitetura MVC (visão geral)](imagens/diagramas/fluxo-01-arquitetura-mvc.png)

**Regra de ouro:** o model não sabe que existe HTTP nem JSON; a view não decide regra de negócio; o controller só traduz a requisição em chamadas ao model e entrega o resultado à view.

## 2. Caminho de uma requisição na API

Exemplo: o totem passa um produto (`POST /api/carrinho/itens`, corpo `codigo=7891000100103&quantidade=1`).

```mermaid
sequenceDiagram
    autonumber
    participant T as Totem (React)
    participant S as servidor.c
    participant R as roteador.c
    participant C as controller_caixa.c
    participant M as Model (estoque / carrinho)
    participant V as view_json.c

    T->>S: POST /api/carrinho/itens
    S->>S: lê linha, cabeçalhos e corpo
    S->>R: Requisicao {metodo, caminho, corpo}
    R->>R: procura na tabela de rotas
    R->>C: chama a Acao (ponteiro para função)
    C->>M: estoque_buscar(codigo)
    M-->>C: Produto* (ou NULL → 404)
    C->>M: carrinho_adicionar(carrinho, produto, 1)
    M-->>C: RES_OK / RES_SEM_ESTOQUE
    C->>V: view_carrinho(carrinho) ou view_erro(resultado)
    V-->>C: Texto com o JSON
    C-->>S: Resposta {status, corpo}
    S-->>T: HTTP 200 + JSON do carrinho
```

![Caminho de uma requisição na API](imagens/diagramas/fluxo-02-requisicao.png)

## 3. Fluxo do caixa de autoatendimento (usuário)

```mermaid
flowchart TD
    A(["Tela inicial<br/>Bora passar as compras?"]) -->|toca na tela| B["Bipa ou digita o código<br/>(teclado na tela ou busca por nome)"]
    B --> C{Produto existe?}
    C -- não --> E1["Ops, código não encontrado<br/>(campo treme)"] --> B
    C -- sim --> D{Tem estoque<br/>para mais 1?}
    D -- não --> E2["Esgotado na prateleira"] --> B
    D -- sim --> F["Item entra no cupom<br/>(flash verde, total atualiza)"]
    F --> G{O que fazer?}
    G -- "passar outro" --> B
    G -- "+ / − / remover" --> F
    G -- "cancelar compra" --> X["Carrinho esvaziado"] --> A
    G -- "Pagar" --> P{Forma de pagamento}
    P -- dinheiro --> P1["Informa o valor recebido"]
    P1 --> P2{Recebido ≥ total?}
    P2 -- não --> E3["Valor insuficiente"] --> P1
    P2 -- sim --> Z
    P -- "cartão / pix" --> Z["Finaliza a venda"]
    Z --> R["Recibo + troco em cédulas e moedas"]
    R -->|nova compra| A
```

![Fluxo do caixa de autoatendimento](imagens/diagramas/fluxo-03-caixa-autoatendimento.png)

## 4. Finalizar compra (`caixa_finalizar`) — sem baixa parcial

Tudo é **conferido e alocado antes** de alterar o estoque. Se qualquer passo falhar, nada muda.

```mermaid
flowchart TD
    I(["POST /api/carrinho/pagamento"]) --> V1{Carrinho vazio?}
    V1 -- sim --> R1([409 CARRINHO_VAZIO])
    V1 -- não --> V2{"Algum item com quantidade<br/>maior que o estoque atual?"}
    V2 -- sim --> R2([409 SEM_ESTOQUE])
    V2 -- não --> V3{"Total (long long)<br/>passa de INT_MAX?"}
    V3 -- sim --> R3([400 INVALIDO])
    V3 -- não --> V4{"Dinheiro e<br/>recebido < total?"}
    V4 -- sim --> R4([402 PAGAMENTO_INSUFICIENTE])
    V4 -- não --> A1["venda_criar: copia itens<br/>para vetor dinâmico (malloc)"]
    A1 --> V5{malloc falhou?}
    V5 -- sim --> R5([500 SEM_MEMORIA<br/>nada foi alterado])
    V5 -- não --> B1["Para cada item:<br/>produto->quantidade -= item->quantidade<br/>fila_registrar(MOV_VENDA)"]
    B1 --> B2["pilha_empilhar(venda)"]
    B2 --> B3["carrinho_esvaziar"]
    B3 --> B4["controller: persistencia_salvar (CSV)"]
    B4 --> OK([201 Venda + troco_detalhado])
```

![Finalizar compra (caixa_finalizar)](imagens/diagramas/fluxo-04-finalizar-compra.png)

## 5. Fluxo do estoque (gerente)

```mermaid
flowchart TD
    G([Área do Gerente]) --> T{Aba}
    T --> RS["Resumo<br/>5 indicadores + gráfico"]
    T --> PR["Produtos<br/>busca + filtro estoque baixo"]
    T --> MV["Movimentações<br/>(fila circular, últimas 50)"]
    T --> VD["Últimas vendas<br/>(pilha, mais recente primeiro)"]

    PR --> AC{Ação}
    AC -- "Novo produto" --> N1{Dados válidos e<br/>código novo?}
    N1 -- não --> NE["400 INVALIDO / 409 DUPLICADO"]
    N1 -- sim --> N2["estoque_inserir (ordenado)<br/>MOV_CADASTRO + salvar CSV"]
    AC -- "Editar" --> E1["produto_atualizar<br/>(nome, preço, mínimo) + salvar"]
    AC -- "Entrada" --> E2["produto_entrada<br/>MOV_ENTRADA + salvar"]
    AC -- "Saída" --> E3{Tem unidades<br/>suficientes?}
    E3 -- não --> E3N["409 SEM_ESTOQUE"]
    E3 -- sim --> E3S["produto_saida<br/>MOV_SAIDA + salvar"]
    AC -- "Remover" --> D1{"Produto está num<br/>carrinho aberto?<br/>(carrinho_contem)"}
    D1 -- sim --> D1N["409 EM_USO<br/>(evita ponteiro pendurado)"]
    D1 -- não --> D1S["estoque_remover (Produto **)<br/>MOV_REMOCAO + salvar"]
```

![Fluxo do estoque (gerente)](imagens/diagramas/fluxo-05-estoque-gerente.png)

## 6. Ciclo de vida da API (memória)

```mermaid
flowchart TD
    S([./build/caixa-api]) --> C1["Contexto: estoque, carrinho,<br/>pilha de vendas, fila"]
    C1 --> C2["persistencia_carregar(data/produtos.csv)"]
    C2 --> L{{"Laço: aceita conexão,<br/>atende, fecha"}}
    L --> L
    L -- "Ctrl+C (SIGINT)" --> F1["persistencia_salvar"]
    F1 --> F2["carrinho_esvaziar · pilha_liberar · estoque_liberar"]
    F2 --> F3([fim, sem vazamento de memória])
```

![Ciclo de vida da API (memória)](imagens/diagramas/fluxo-06-ciclo-vida-api.png)

## 7. Pagamento simulado com estados (cartão e Pix)

Arquivo: `api/src/model/pagamento.c`. Dinheiro não passa por aqui: finaliza direto. Só o estado **PENDENTE** trava o cupom.

```mermaid
stateDiagram-v2
    [*] --> NENHUM
    NENHUM --> PENDENTE: pagar com cartão ou Pix
    PENDENTE --> NENHUM: aprovado (caixa_finalizar cria a venda)
    PENDENTE --> RECUSADO: recusado ou falha ao finalizar
    RECUSADO --> PENDENTE: tentar de novo
    PENDENTE --> NENHUM: desistir (itens continuam no cupom)
    RECUSADO --> NENHUM: desistir
    note right of PENDENTE: incluir, alterar, remover ou cancelar → 409 PAGAMENTO_PENDENTE
```

![Pagamento simulado com estados](imagens/diagramas/fluxo-07-pagamento-estados.png)

## 8. Produto +18 e atendente

A regra mora no model (`caixa_finalizar` e `pagamento_solicitar`), então vale para dinheiro, cartão e Pix.

```mermaid
flowchart TD
    A([passa o produto]) --> B{"produto tem<br/>restrito_idade?"}
    B -- não --> C[entra no cupom liberado]
    B -- sim --> D["entra no cupom com<br/>liberado = false"]
    D --> E["totem mostra: chame o atendente"]
    E --> F["POST /api/atendente/chamar<br/>motivo=idade"]
    F --> G["atendente confere o documento<br/>POST /api/atendente/liberar"]
    G --> H["todos os itens +18 atuais<br/>ficam liberados"]
    C --> P{"Pagar?"}
    H --> P
    D -.->|tentar pagar sem liberar| X["409 AGUARDANDO_ATENDENTE"]
    P --> OK(["segue para o pagamento"])
    H -.->|novo item +18 depois| D
```

![Produto +18 e atendente](imagens/diagramas/fluxo-08-atendente-18.png)

## 9. Inventário — validar tudo, depois aplicar

Arquivo: `api/src/model/inventario.c`. Se **um** item estiver errado, **nada** muda no estoque.

```mermaid
flowchart TD
    S(["POST /api/inventario<br/>contagens=cod:qtd,cod:qtd…<br/>motivo, observacao"]) --> P0{"pagamento<br/>pendente?"}
    P0 -- sim --> E409["409 PAGAMENTO_PENDENTE"]
    P0 -- não --> P1["inventario_preparar:<br/>lê cada par e procura o nó do estoque"]
    P1 --> V{"todos válidos?<br/>(existe, sem repetido,<br/>contagem 0..máximo, até 100 itens)"}
    V -- não --> L["libera o vetor<br/>400 INVALIDO ou 404"]
    L --> N([estoque sem nenhuma mudança])
    V -- sim --> R["reserva espaço para os eventos"]
    R --> A["inventario_aplicar:<br/>quantidade = contagem em cada nó"]
    A --> M["registra um movimento por item<br/>com diferença ≠ 0 (saldo anterior → novo)"]
    M --> G["grava estoque e movimentos"]
    G --> F([200: itens com anterior, contagem e diferença])
```

![Inventário — validar tudo, depois aplicar](imagens/diagramas/fluxo-09-inventario.png)

## 10. Gravação em disco depois de uma venda

Arquivo: `api/src/model/historico.c`. A memória é a fonte da verdade; o disco é uma cópia.

```mermaid
flowchart TD
    S([venda concluída na memória]) --> V["append em produtos.csv.vendas.csv"]
    V --> E["regrava produtos.csv<br/>(arquivo temporário + rename)"]
    E --> M["append em produtos.csv.movimentos.csv"]
    M --> Q{"as três gravações<br/>deram certo?"}
    Q -- sim --> OK(["resposta normal<br/>gravacao_ok = true"])
    Q -- não --> AV(["a venda continua valendo<br/>resposta traz 'aviso'<br/>gravacao_ok = false"])
    AV --> T["próxima operação ou Ctrl+C<br/>tenta gravar as pendências de novo"]
```

![Gravação em disco depois de uma venda](imagens/diagramas/fluxo-10-gravacao.png)
