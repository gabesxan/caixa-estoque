# Fluxogramas do Bip!

Os diagramas estão em Mermaid: o GitHub e o VS Code (com a extensão de pré-visualização de Markdown) desenham direto. Todos seguem a mesma paleta da identidade visual do Bip! (`docs/direcao-visual.md`: verde `#16A34A`, laranja `#F97316` para alertas e fundo claro `#FAF8F4`). As capturas de tela das telas reais ficam em [`docs/imagens/`](imagens/).

## 1. Arquitetura MVC (visão geral)

O mesmo padrão aparece nos dois lados: na API em C e no front em React.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    subgraph Front["Front-end (React)"]
      direction TB
      FV("View<br/>views/pages e components<br/>(só desenha)")
      FC("Controller<br/>controllers/useCaixa, useEstoque<br/>(estado e ações)")
      FS("Service<br/>services/api.ts<br/>(único lugar com fetch)")
      FM("Model<br/>models/<br/>(tipos e funções puras)")
      FV -- "clique" --> FC
      FC -- "estado novo" --> FV
      FC --> FS
      FC --> FM
    end

    subgraph API["API em C"]
      direction TB
      HS("http/servidor.c<br/>(socket, lê e escreve HTTP)")
      RT("http/roteador.c<br/>(tabela de rotas com<br/>ponteiro para função)")
      CT("Controller<br/>caixa, estoque, pagamento,<br/>atendente e inventário")
      MD("Model<br/>produto, carrinho, venda,<br/>movimentacao, caixa, pagamento,<br/>inventario, historico, persistencia")
      VW("View<br/>view_json.c + texto.c<br/>(monta o JSON)")
      HS --> RT --> CT
      CT --> MD
      CT --> VW
      VW --> HS
    end

    FS -- "HTTP /api/...<br/>form-urlencoded" --> HS
    HS -- "JSON" --> FS
    MD <--> CSV[("data/produtos.csv<br/>+ .vendas / .movimentos")]
```

![Arquitetura MVC (visão geral)](imagens/diagramas/fluxo-01-arquitetura-mvc.png)

**Regra de ouro:** o model não sabe que existe HTTP nem JSON; a view não decide regra de negócio; o controller só traduz a requisição em chamadas ao model e entrega o resultado à view.

## 2. Caminho de uma requisição na API

Exemplo: o totem passa um produto (`POST /api/carrinho/itens`, corpo `codigo=7891000100103&quantidade=1`).

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'actorBkg': '#DCFCE7', 'actorBorder': '#16A34A', 'actorTextColor': '#16161A', 'signalColor': '#374151', 'noteBkgColor': '#FFEDD5', 'noteBorderColor': '#F97316'}}}%%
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
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    A(["Tela inicial<br/>Bora passar as compras?"]) -->|toca na tela| B("Bipa ou digita o código<br/>(teclado na tela ou busca por nome)")
    B --> C{Produto existe?}
    C -- não --> E1("Ops, código não encontrado<br/>(campo treme)") --> B
    C -- sim --> D{Tem estoque<br/>para mais 1?}
    D -- não --> E2("Esgotado na prateleira") --> B
    D -- sim --> F("Item entra no cupom<br/>(flash verde, total atualiza)")
    F --> G{O que fazer?}
    G -- "passar outro" --> B
    G -- "+ / − / remover" --> F
    G -- "cancelar compra" --> X("Carrinho esvaziado") --> A
    G -- "Pagar" --> P{Forma de pagamento}
    P -- dinheiro --> P1("Informa o valor recebido")
    P1 --> P2{Recebido ≥ total?}
    P2 -- não --> E3("Valor insuficiente") --> P1
    P2 -- sim --> Z
    P -- "cartão / pix" --> Z("Finaliza a venda")
    Z --> R("Recibo + troco em cédulas e moedas")
    R -->|nova compra| A

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class E1,E2,E3 alerta
```

![Fluxo do caixa de autoatendimento](imagens/diagramas/fluxo-03-caixa-autoatendimento.png)

## 4. Finalizar compra (`caixa_finalizar`) — sem baixa parcial

Tudo é **conferido e alocado antes** de alterar o estoque. Se qualquer passo falhar, nada muda.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    I(["POST /api/carrinho/pagamento"]) --> V1{Carrinho vazio?}
    V1 -- sim --> R1(["409 CARRINHO_VAZIO"])
    V1 -- não --> V1B{"Item +18 ainda<br/>não liberado?"}
    V1B -- sim --> R1B(["409 AGUARDANDO_ATENDENTE"])
    V1B -- não --> V2{"Algum item com quantidade<br/>maior que o estoque atual?"}
    V2 -- sim --> R2(["409 SEM_ESTOQUE"])
    V2 -- não --> V3{"Total (long long)<br/>passa de INT_MAX?"}
    V3 -- sim --> R3(["400 INVALIDO"])
    V3 -- não --> V4{"Dinheiro e<br/>recebido < total?"}
    V4 -- sim --> R4(["402 PAGAMENTO_INSUFICIENTE"])
    V4 -- não --> A1("venda_criar: copia itens<br/>para vetor dinâmico (malloc)")
    A1 --> V5{malloc falhou?}
    V5 -- sim --> R5(["500 SEM_MEMORIA<br/>nada foi alterado"])
    V5 -- não --> B1("Para cada item:<br/>produto->quantidade -= item->quantidade<br/>fila_registrar(MOV_VENDA)")
    B1 --> B2("pilha_empilhar(venda)")
    B2 --> B3("carrinho_esvaziar")
    B3 --> B4("controller: contexto_salvar (disco)")
    B4 --> OK(["201 Venda + troco_detalhado"])

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class R1,R1B,R2,R3,R4,R5 alerta
```

![Finalizar compra (caixa_finalizar)](imagens/diagramas/fluxo-04-finalizar-compra.png)

## 5. Fluxo do estoque (gerente)

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    G(["Área do Gerente"]) --> T{Aba}
    T --> RS("Resumo<br/>indicadores + gráfico")
    T --> PR("Produtos<br/>busca + filtro estoque baixo")
    T --> MV("Movimentações<br/>(fila circular, últimas 50)")
    T --> VD("Últimas vendas<br/>(pilha, mais recente primeiro)")

    PR --> AC{Ação}
    AC -- "Novo produto" --> N1{Dados válidos e<br/>código novo?}
    N1 -- não --> NE("400 INVALIDO / 409 DUPLICADO")
    N1 -- sim --> N2("estoque_inserir (ordenado)<br/>MOV_CADASTRO + salvar")
    AC -- "Editar" --> E1("produto_atualizar<br/>(nome, preço, mínimo, custo, +18) + salvar")
    AC -- "Entrada" --> E2("produto_entrada_com_custo<br/>MOV_ENTRADA + salvar")
    AC -- "Saída" --> E3{Tem unidades<br/>suficientes?}
    E3 -- não --> E3N("409 SEM_ESTOQUE")
    E3 -- sim --> E3S("produto_saida (com motivo)<br/>MOV_SAIDA + salvar")
    AC -- "Remover" --> D1{"Produto está num<br/>carrinho aberto?<br/>(carrinho_contem)"}
    D1 -- sim --> D1N("409 EM_USO<br/>(evita ponteiro pendurado)")
    D1 -- não --> D1S("estoque_remover (Produto **)<br/>MOV_REMOCAO + salvar")

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class NE,E3N,D1N alerta
```

![Fluxo do estoque (gerente)](imagens/diagramas/fluxo-05-estoque-gerente.png)

## 6. Ciclo de vida da API (memória)

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    S(["./build/caixa-api"]) --> C1("Contexto: estoque, carrinho,<br/>pagamento, vendas, movimentos, historico")
    C1 --> C2("persistencia_carregar + historico_carregar")
    C2 --> L{{"Laço: aceita conexão,<br/>atende, fecha"}}
    L --> L
    L -- "Ctrl+C (SIGINT)" --> F1("contexto_salvar")
    F1 --> F2("contexto_liberar:<br/>historico · carrinho · vendas · estoque")
    F2 --> F3(["fim, sem vazamento de memória"])
```

![Ciclo de vida da API (memória)](imagens/diagramas/fluxo-06-ciclo-vida-api.png)

## 7. Pagamento simulado com estados (cartão e Pix)

Arquivo: `api/src/model/pagamento.c`. Dinheiro não passa por aqui: finaliza direto. Só o estado **PENDENTE** trava o cupom.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'noteBkgColor': '#FFEDD5', 'noteBorderColor': '#F97316'}}}%%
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
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    A(["passa o produto"]) --> B{"produto tem<br/>restrito_idade?"}
    B -- não --> C("entra no cupom liberado")
    B -- sim --> D("entra no cupom com<br/>liberado = false")
    D --> E("totem mostra: chame o atendente")
    E --> F("POST /api/atendente/chamar<br/>motivo=idade")
    F --> G("atendente confere o documento<br/>POST /api/atendente/liberar")
    G --> H("todos os itens +18 atuais<br/>ficam liberados")
    C --> P{"Pagar?"}
    H --> P
    D -.->|tentar pagar sem liberar| X("409 AGUARDANDO_ATENDENTE")
    P --> OK(["segue para o pagamento"])
    H -.->|novo item +18 depois| D

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class D,X alerta
```

![Produto +18 e atendente](imagens/diagramas/fluxo-08-atendente-18.png)

## 9. Inventário — validar tudo, depois aplicar

Arquivo: `api/src/model/inventario.c`. Se **um** item estiver errado, **nada** muda no estoque.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    S(["POST /api/inventario<br/>contagens=cod:qtd,cod:qtd…<br/>motivo, observacao"]) --> P0{"pagamento<br/>pendente?"}
    P0 -- sim --> E409("409 PAGAMENTO_PENDENTE")
    P0 -- não --> P1("inventario_preparar:<br/>lê cada par e procura o nó do estoque")
    P1 --> V{"todos válidos?<br/>(existe, sem repetido,<br/>contagem 0..máximo, até 100 itens)"}
    V -- não --> L("libera o vetor<br/>400 INVALIDO ou 404")
    L --> N(["estoque sem nenhuma mudança"])
    V -- sim --> R("reserva espaço para os eventos")
    R --> A("inventario_aplicar:<br/>quantidade = contagem em cada nó")
    A --> M("registra um movimento por item<br/>com diferença ≠ 0 (saldo anterior → novo)")
    M --> G("grava estoque e movimentos")
    G --> F(["200: itens com anterior, contagem e diferença"])

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class E409,L alerta
```

![Inventário — validar tudo, depois aplicar](imagens/diagramas/fluxo-09-inventario.png)

## 10. Gravação em disco depois de uma venda

Arquivo: `api/src/model/historico.c`. A memória é a fonte da verdade; o disco é uma cópia.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    S(["venda concluída na memória"]) --> V("append em produtos.csv.vendas.csv")
    V --> E("regrava produtos.csv<br/>(arquivo temporário + rename)")
    E --> M("append em produtos.csv.movimentos.csv")
    M --> Q{"as três gravações<br/>deram certo?"}
    Q -- sim --> OK(["resposta normal<br/>gravacao_ok = true"])
    Q -- não --> AV(["a venda continua valendo<br/>resposta traz 'aviso'<br/>gravacao_ok = false"])
    AV --> T("próxima operação ou Ctrl+C<br/>tenta gravar as pendências de novo")

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class AV alerta
```

![Gravação em disco depois de uma venda](imagens/diagramas/fluxo-10-gravacao.png)

## 11. Fila de clientes: enqueue, dequeue e transferência de posse

Arquivos: `api/src/model/fila_clientes.c` e `api/src/main_cli.c`. Enquanto está na fila, o nó `Cliente` pertence à fila; ao chamar (`fila_clientes_chamar`), a posse passa para `main_cli.c` (`demo->atendido`) até `cliente_liberar` chamar `free`.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TB
    subgraph FC["1. model/fila_clientes.c — posse da fila"]
        direction LR
        E1("fila_clientes_entrar<br/>malloc Cliente + carrinho vazio<br/>liga em fila->fim — O(1)")
        Q["inicio -> [Maria #1] -> [João #2] -> NULL<br/>fim aponta para João #2"]
        E2("fila_clientes_chamar<br/>desliga inicio e zera proximo — O(1)<br/>transfere a posse do nó")
        E1 --> Q --> E2
    end

    subgraph CLI["2. main_cli.c — posse do caixa"]
        direction LR
        C1("demo->atendido = Maria #1<br/>usa o carrinho do cliente<br/>bipa, insere/remove por posição")
        C2{"Fim do<br/>atendimento"}
        C3("pagar:<br/>caixa_finalizar +<br/>troco_decompor")
        C4("desistir:<br/>cancela compra")
        C1 --> C2
        C2 -->|pagar| C3
        C2 -->|desistir| C4
    end

    subgraph FREE["3. Liberação — model/fila_clientes.c"]
        direction LR
        F1("cliente_liberar(atendido)<br/>1. carrinho_esvaziar (free nos itens)<br/>2. free(cliente) · 3. atendido = NULL")
    end

    E1 -.->|"&entrou (const Cliente **): emprestado p/ senha"| C1
    E2 ==>|"Cliente * (posse transferida)"| C1
    C3 --> F1
    C4 --> F1

    classDef verde fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#16161A
    classDef memoria fill:#FEE2E2,stroke:#DC2626,stroke-width:1.5px,color:#16161A
    classDef neutro fill:#FFFFFF,stroke:#64748B,stroke-width:1.5px,color:#16161A
    class E1,E2 verde
    class Q,C1,C2,C3,C4 neutro
    class F1 memoria
```

![Fila de clientes: enqueue, dequeue e transferência de posse](imagens/diagramas/fluxo-11-fila-clientes.png)

## 12. Carrinho: inserir e remover em qualquer posição

Arquivo: `api/src/model/carrinho.c` (`elo_da_posicao`, `carrinho_inserir_em` e `carrinho_remover_em`). Com `ItemCarrinho **elo`, trocar o ponteiro no início ou no meio usa a mesma atribuição, sem deslocar nenhum item.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TB
    subgraph INS["Inserir na posição 1 — carrinho_inserir_em(carrinho, Banana, 2, 1)"]
        direction TB
        subgraph INSA["Antes"]
            direction LR
            IA0("inicio") --> IA1("0: Arroz") --> IA2("1: Café") --> IAN(("NULL"))
        end
        subgraph INSB["Depois — elo_da_posicao(1): novo->proximo = *elo; *elo = novo"]
            direction LR
            IB0("inicio") --> IB1("0: Arroz") --> IB2("1: Banana (novo)") --> IB3("2: Café") --> IBN(("NULL"))
        end
        INSA --> INSB
    end

    subgraph REM["Remover da posição 1 — carrinho_remover_em(carrinho, 1)"]
        direction TB
        subgraph REMA["Antes"]
            direction LR
            RA0("inicio") --> RA1("0: Arroz") --> RA2("1: Banana (free)") --> RA3("2: Café") --> RAN(("NULL"))
        end
        subgraph REMB["Depois — *elo = removido->proximo; free(removido)"]
            direction LR
            RB0("inicio") --> RB1("0: Arroz") --> RB2("1: Café (produto intacto)") --> RBN(("NULL"))
        end
        REMA --> REMB
    end

    INS ~~~ REM

    classDef verde fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#16161A
    classDef laranja fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    classDef neutro fill:#FFFFFF,stroke:#64748B,stroke-width:1.5px,color:#16161A
    class IB2 verde
    class RA2 laranja
    class IA0,IA1,IA2,IB0,IB1,IB3,RA0,RA1,RA3,RB0,RB1,RB2 neutro
```

![Carrinho inserindo e removendo em qualquer posição](imagens/diagramas/fluxo-12-carrinho-posicao.png)

## 13. Demo no terminal (`main_cli.c`): menu e estruturas

Arquivo: `api/src/main_cli.c`. Executa o mesmo model da API em um menu interativo (`make -C api cli`), sem gravar em disco.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    subgraph INIT["Início — main_cli.c"]
        direction TB
        M0("persistencia_carregar<br/>produtos-demo.csv") --> MENU("Menu interativo<br/>(opções 0 a 12)")
    end

    subgraph OPCOES["Opções do menu"]
        direction TB
        O1("1 Entrar · 2 Ver fila<br/>3 Chamar próximo")
        O2("4 Bipar · 5 Inserir pos.<br/>6 Remover pos. · 7 Ver<br/>11 Atendente +18 · 12 Desistir")
        O3("8 Pagar em dinheiro")
        O4("9 Última venda (peek)")
        O5("10 Movimentações")
        O6("0 Sair")
    end

    subgraph EDS["Estruturas de dados acionadas"]
        direction TB
        ED1("FilaClientes — fila FIFO<br/>fila_clientes.c (O(1))")
        ED2("Carrinho — lista por posição<br/>carrinho.c + ponteiro p/ Estoque")
        ED3("Estoque — lista ordenada<br/>produto.c (baixa no pagamento)")
        ED4("PilhaVendas — pilha LIFO<br/>venda.c + troco_decompor (guloso)")
        ED5("FilaMovimentos — fila circular<br/>movimentacao.c (50 posições)")
        ED6("Liberação completa (free)<br/>atendido → fila → pilha → estoque")
    end

    MENU --> O1 --> ED1
    MENU --> O2 --> ED2
    ED2 -.->|empresta Produto *| ED3
    MENU --> O3 --> ED3
    O3 --> ED4
    O3 --> ED5
    MENU --> O4 --> ED4
    MENU --> O5 --> ED5
    MENU --> O6 --> ED6

    classDef verde fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#16161A
    classDef laranja fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    classDef memoria fill:#FEE2E2,stroke:#DC2626,stroke-width:1.5px,color:#16161A
    classDef neutro fill:#FFFFFF,stroke:#64748B,stroke-width:1.5px,color:#16161A
    class MENU,ED1,ED2,ED3,ED4,ED5 verde
    class O3 laranja
    class ED6 memoria
    class M0,O1,O2,O4,O5,O6 neutro
```

![Demo no terminal (main_cli.c): menu e estruturas](imagens/diagramas/fluxo-13-demo-terminal.png)

## 14. Como os ponteiros passam entre arquivos (4 caminhos)

Resumo dos quatro caminhos principais de endereços entre arquivos da API e da CLI — conferidos diretamente no código em `api/src/`.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TB
    subgraph P1["1. Contexto * (estado único, sem globais)"]
        direction LR
        A1("main.c<br/>Contexto contexto") -->|"&contexto"| A2("servidor.c<br/>servidor_rodar") --> A3("roteador.c<br/>rota->acao(...)") --> A4("controller_*.c<br/>lê e valida") --> A5("model/*.c<br/>altera estruturas")
    end

    subgraph P2["2. Produto * (emprestado até virar cópia na venda)"]
        direction LR
        B1("produto.c<br/>estoque_buscar") -->|"Produto *"| B2("controller_caixa.c<br/>carrinho_incluir") --> B3("carrinho.c<br/>item->produto = p") --> B4("caixa.c<br/>baixa quantidade") -->|"strcpy"| B5("venda.c<br/>ItemVenda (cópia)")
    end

    subgraph P3["3. const Venda ** (parâmetro de saída)"]
        direction LR
        D1("controller_pagamento.c<br/>const Venda *venda") -->|"&venda"| D2("pagamento.c<br/>pagamento_aprovar") --> D3("caixa.c<br/>*venda_criada = venda") -.->|"const Venda *<br/>(emprestado)"| D4("view_json.c<br/>view_venda")
    end

    subgraph P4["4. Cliente * (transferência de posse)"]
        direction LR
        E1("fila_clientes.c<br/>entrar / chamar") ==>|"Cliente * (posse)"| E2("main_cli.c<br/>demo->atendido") --> E3("fila_clientes.c<br/>cliente_liberar (free)")
    end

    P1 ~~~ P2 ~~~ P3 ~~~ P4

    classDef verde fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#16161A
    classDef laranja fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    classDef memoria fill:#FEE2E2,stroke:#DC2626,stroke-width:1.5px,color:#16161A
    classDef neutro fill:#FFFFFF,stroke:#64748B,stroke-width:1.5px,color:#16161A
    class A1,B1,D1,E1 verde
    class A3,B3,D3,E2 laranja
    class E3 memoria
    class A2,A4,A5,B2,B4,B5,D2,D4 neutro
```

![Caminhos dos ponteiros entre arquivos](imagens/diagramas/fluxo-14-ponteiros-arquivos.png)
