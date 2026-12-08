# Bip! — Caixa de autoatendimento e Estoque

Projeto didático para a disciplina de **Estrutura de Dados**: um totem de autoatendimento de mercadinho e uma área de estoque para o gerente, com **API em C** (C11, sem bibliotecas externas) e **front-end em React + TypeScript**, ambos organizados em **MVC** e comentados em português.

## Prova Prática 02 — Estrutura de Dados

- **Aluno:** Gabriel Bizerra
- **ED implementada:** **Listas** (lista simplesmente encadeada dinâmica, com `malloc`/`free` e ponteiros), usadas também como **Fila** e **Pilha**:
  - **Fila de clientes** esperando o caixa (FIFO dinâmica): `api/src/model/fila_clientes.h` e `api/src/model/fila_clientes.c`;
  - **Carrinho** com inserir e remover em **qualquer posição**: `api/src/model/carrinho.h` e `api/src/model/carrinho.c`;
  - **Estoque** em lista encadeada ordenada: `api/src/model/produto.h` e `api/src/model/produto.c`;
  - **Pilha de vendas** (LIFO): `api/src/model/venda.h` e `api/src/model/venda.c`.
- **Aplicação prática:** Caixa de Supermercado Automatizado com Carrinho de Compras. Os clientes esperam numa fila, cada um tem o próprio carrinho, e no caixa os itens podem ser inseridos ou removidos em qualquer posição antes do pagamento.
- **Funções essenciais da fila de clientes:** criar (`fila_clientes_iniciar`), inserir (`fila_clientes_entrar`, enqueue), remover (`fila_clientes_chamar`, dequeue), consultar (`fila_clientes_proximo`, front), verificar se está vazia (`fila_clientes_vazia`) e liberar (`fila_clientes_liberar`).
- **Funções essenciais do carrinho:** criar (`carrinho_iniciar`), inserir (`carrinho_inserir_em`, `carrinho_adicionar`), remover (`carrinho_remover_em`, `carrinho_remover`), consultar (`carrinho_buscar`), verificar se está vazio (`carrinho_vazio`) e liberar (`carrinho_esvaziar`).

---

## Como rodar

Requisitos: compilador C (`cc`/`gcc`/`clang`) com `make`, e Node.js 22+ para a interface web.

### 1. Demonstração no terminal (Modalidade 1)

```sh
make -C api cli      # compila api/src/main_cli.c e abre o menu interativo
```

O menu lê `api/data/produtos-demo.csv` (65 produtos reais, sem gravar em disco) e mostra a estrutura acionada em cada passo (`[FILA]`, `[LISTA]`, `[ESTOQUE]`, `[PILHA]`, `[CIRCULAR]`, `[GULOSO]`).

Roteiro de 2 minutos:

| Passo | Digite | O que mostra |
|---|---|---|
| 1 | `1`, `Maria`, depois `1`, `João` | Enqueue: dois clientes entram no fim da fila (`O(1)`) |
| 2 | `2` | Percorre a fila pelos ponteiros `proximo`: Maria, João |
| 3 | `3` | Dequeue: Maria vai ao caixa (`main_cli.c` assume a posse do nó) |
| 4 | `4`, `7894900011517` | Bipa Coca-Cola 2L (entra no fim da lista) |
| 5 | `4`, `7896045523412` | Bipa Heineken 350ml (item +18 entra bloqueado) |
| 6 | `5`, `7894900027037`, `0`, `2` | Insere 2 Coca-Cola 3L na **posição 0** sem deslocar nós |
| 7 | `7` | Lista o carrinho com as posições 0, 1 e 2 |
| 8 | `8`, `5000` | Pagamento recusado: falta liberar o item +18 |
| 9 | `6`, `2` | Remove a **posição 2** (Heineken) com `free`; produto fica no estoque |
| 10 | `8`, `5000` | Paga R$ 36,47 com R$ 50,00: push na pilha e troco guloso (R$ 13,53) |
| 11 | `9`, depois `2` | Topo da pilha (`peek`) e João ainda na fila |
| 12 | `0` | Sai liberando toda a memória |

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

### 2. Interface web (API em C + React)

```sh
# Terminal 1 — API em C (http://127.0.0.1:8080)
make -C api run

# Ou usando a base de demonstração com 65 produtos reais (sem alterar o repo):
make -C api all
cp api/data/produtos-demo.csv /tmp/produtos-demo.csv
./api/build/caixa-api 8080 /tmp/produtos-demo.csv

# Terminal 2 — Front-end React (http://localhost:5173)
cd web && npm install && npm run dev
```

- **Totem:** `http://localhost:5173/` · **Gerente:** `http://localhost:5173/gerente`
- Pare a API com `Ctrl+C`: ela salva `api/data/produtos.csv` (e os logs `.vendas.csv` / `.movimentos.csv`) e libera toda a memória antes de sair.

| Totem de autoatendimento (`/`) | Área do gerente (`/gerente`) |
|---|---|
| ![Totem com item no cupom](docs/imagens/f10-cupom-1366.png) | ![Resumo do gerente](docs/imagens/f10-resumo-1366.png) |

### 3. Testes

```sh
make -C api test        # testes unitários das estruturas, persistência, texto e HTTP
make -C api sanitize    # mesmos testes com AddressSanitizer e UndefinedBehaviorSanitizer
make -C api test-api    # sobe a API real e testa todas as rotas com curl

cd web && npm run test && npm run lint && npm run typecheck && npm run build
```

---

## Arquitetura

O sistema segue **MVC** nos dois lados e conversa via HTTP (`application/x-www-form-urlencoded` na entrada, JSON na saída; o proxy do Vite encaminha `/api/*` para `127.0.0.1:8080`):

- **API em C (`api/src/`):** `http/servidor.c` (sockets POSIX) e `http/roteador.c` (tabela de 25 rotas por ponteiro para função `Acao`) despacham para os `controller/*.c`; os controllers chamam o `model/*.c` (onde moram as estruturas de dados e regras, sem saber de HTTP) e pedem à `view/view_json.c` + `view/texto.c` o JSON de resposta. Todo o estado vive em um único `Contexto` criado em `main.c` e passado por ponteiro (`Contexto *`), sem variáveis globais.
- **Front-end (`web/src/`):** `models/` (tipos e funções puras), `services/api.ts` (único arquivo com `fetch`), `controllers/` (hooks `useCaixa`, `useFila` e `useEstoque`) e `views/` (páginas e componentes como `FilaPainel.tsx`).

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    subgraph Front["Front-end (React)"]
      direction TB
      FV("View<br/>views/pages e components<br/>(inclui FilaPainel.tsx)")
      FC("Controller<br/>useCaixa, useFila, useEstoque<br/>(estado e ações)")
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
      RT("http/roteador.c<br/>(25 rotas com<br/>ponteiro para função)")
      CT("Controller<br/>caixa, fila, estoque, pagamento,<br/>atendente e inventário")
      MD("Model<br/>produto, carrinho, fila_clientes,<br/>venda, movimentacao, caixa,<br/>pagamento, inventario, historico")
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

---

## Como o código funciona

Cada bloco abaixo mostra o que acontece no sistema, quais funções e arquivos executam e qual conceito de ponteiro está aplicado ali.

### 1. Fila de clientes (terminal e tela usando a mesma estrutura em C)
A mesma **fila FIFO dinâmica** em `api/src/model/fila_clientes.c` serve tanto a demonstração no terminal (`api/src/main_cli.c`) quanto a interface web (`api/src/controller/controller_fila.c` + `web/src/controllers/useFila.ts` + `web/src/views/components/FilaPainel.tsx`), pelas rotas `GET /api/fila` (`fila_obter`), `POST /api/fila` (`fila_entrar`, campo `nome`) e `POST /api/fila/chamar` (`fila_chamar`, devolvendo `409 FILA_VAZIA` ou `409 CAIXA_OCUPADO`).

`FilaClientes` guarda dois ponteiros: `inicio` (saída) e `fim` (entrada). `fila_clientes_entrar` aloca um `Cliente` com `malloc`, liga em `fila->fim->proximo` em `O(1)` e, quando solicitado (`main_cli.c`), devolve o endereço emprestado via **ponteiro para ponteiro de saída** (`const Cliente **entrou`). `fila_clientes_chamar` desliga `fila->inicio` em `O(1)`, zera `proximo` e **transfere a posse do nó** para `contexto->atendido` (na API) ou `demo->atendido` (no terminal). Ao concluir a venda ou cancelar a compra, `contexto_encerrar_atendimento` (`controller/contexto.c`) chama `cliente_liberar` (`free`) e **já puxa o próximo**: faz o dequeue do primeiro da fila para `contexto->atendido` (ou `NULL` se a fila estiver vazia). A tela, ao ver um cliente chamado, pula a abertura e abre o caixa direto.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TB
    subgraph FC["1. model/fila_clientes.c — posse da fila"]
        direction LR
        E1("fila_clientes_entrar<br/>malloc Cliente<br/>liga em fila->fim — O(1)")
        Q["inicio -> [Maria #1] -> [João #2] -> NULL<br/>fim aponta para João #2"]
        E2("fila_clientes_chamar<br/>desliga inicio e zera proximo — O(1)<br/>transfere a posse do nó")
        E1 --> Q --> E2
    end

    subgraph CLI["2. controller_fila.c (API) ou main_cli.c (terminal) — posse do caixa"]
        direction LR
        C1("contexto->atendido / demo->atendido<br/>cliente atual no caixa<br/>(tela: FilaPainel.tsx + useFila.ts)")
        C2{"Fim do<br/>atendimento"}
        C3("venda aprovada:<br/>caixa_finalizar")
        C4("compra cancelada<br/>ou desistência")
        C1 --> C2
        C2 -->|pagar| C3
        C2 -->|cancelar| C4
    end

    subgraph FREE["3. Liberação — contexto.c / fila_clientes.c"]
        direction LR
        F1("contexto_encerrar_atendimento → cliente_liberar<br/>1. carrinho_esvaziar · 2. free(cliente) · 3. atendido = próximo da fila (ou NULL)")
    end

    E1 -.->|"&entrou (const Cliente **): emprestado (CLI)"| C1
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

### 2. Bipar e buscar no estoque
Ao bipar um código no totem, `carrinho_incluir` (`api/src/controller/controller_caixa.c`) valida o dígito verificador EAN-8/EAN-13 com `codigo_conferir_ean` e chama `estoque_buscar` (`api/src/model/produto.c`). O estoque é uma lista encadeada ordenada por código: o ponteiro `atual` avança seguindo `atual->proximo` e **para cedo** assim que `strcmp(atual->codigo, codigo) > 0`. Se encontrar, devolve um **ponteiro emprestado** (`Produto *`) diretamente para o nó dentro da lista, sem copiar a struct.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    E("Estoque<br/>inicio · tamanho=3") --> A("7891000100103<br/>Água mineral<br/>proximo")
    A --> B("7891000200202<br/>Café torrado<br/>proximo")
    B --> C("7891000300301<br/>Pão de queijo<br/>proximo")
    C --> N(("NULL"))
```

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

### 3. Carrinho: inserir e remover por posição e ponteiro emprestado
Em `api/src/model/carrinho.c`, cada `ItemCarrinho` guarda `Produto *produto` (o endereço do nó do estoque, não uma cópia). Assim, qualquer edição de preço ou saldo no estoque aparece imediatamente no carrinho. Para adicionar no fim (`carrinho_adicionar`), inserir em qualquer índice (`carrinho_inserir_em`) ou remover de qualquer índice (`carrinho_remover_em`), o código usa **ponteiro para ponteiro** (`ItemCarrinho **elo`, retornado por `elo_da_posicao`), que aponta para `&carrinho->inicio` ou para `&anterior->proximo`. Trocar o elo na posição `0` ou no meio da lista usa as mesmas duas linhas (`novo->proximo = *elo; *elo = novo`), sem deslocar nenhum item e sem caso especial para a cabeça da lista.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    CR("Carrinho.inicio") --> I1("Item<br/>produto=* · qtd=2") --> I2("Item<br/>produto=* · qtd=1") --> NC(("NULL"))
    ES("Estoque.inicio") --> P1("Água") --> P2("Café") --> P3("Pão") --> NE(("NULL"))
    I1 -.->|aponta| P1
    I2 -.->|aponta| P3
```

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

### 4. Produto +18 e atendente
A flag `restrito_idade` fica no `Produto` (compartilhado no estoque), mas a flag `liberado` fica em cada `ItemCarrinho`. Como `item->produto` é um ponteiro emprestado, `carrinho_pendente_atendente` (`api/src/model/carrinho.c`) segue `item->produto->restrito_idade` e bloqueia o pagamento se algum item +18 tiver `liberado == 0`. Guardar `liberado` no item evita que a liberação "vaze" para o próximo cliente e garante que um novo item +18 bipado depois volte a exigir `carrinho_liberar_atendente` (`controller_atendente.c`).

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

### 5. Pagamento e troco
Em dinheiro, `carrinho_pagar` (`controller_caixa.c`) chama `caixa_finalizar` (`api/src/model/caixa.c`) direto. Em cartão e Pix, `api/src/model/pagamento.c` controla uma máquina de estados (`PAGAMENTO_NENHUM` → `PAGAMENTO_PENDENTE` → `PAGAMENTO_RECUSADO` ou `NENHUM`), passada por ponteiro (`&contexto->pagamento`): enquanto `PENDENTE`, `pagamento_permitir_edicao` trava edições no carrinho (`409`). Quando há troco em dinheiro, `troco_decompor` (`api/src/model/venda.c`) aplica o **algoritmo guloso** sobre as 13 denominações do Real (`VALORES_TROCO`), preenchendo o vetor de saída `quantidades[13]` em `O(1)`.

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

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    S(["troco em centavos"]) --> L{"para cada valor<br/>20000 … 1"}
    L --> Q("quantidade[i] = troco / valor<br/>troco = troco % valor")
    Q --> L
    L -- acabou --> F(["quantidades[13] preenchido"])
```

### 6. Venda, recibo e pilha
`caixa_finalizar` (`api/src/model/caixa.c`) valida tudo **antes** de alterar qualquer estrutura. Só então `venda_criar` (`api/src/model/venda.c`) aloca uma `Venda` e um **vetor dinâmico** `ItemVenda *itens = malloc(qtd * sizeof *itens)`, **copiando** código, nome e preço com `strcpy` para que o recibo nunca mude se o produto for editado depois. Em seguida baixa `item->produto->quantidade`, empilha com `pilha_empilhar` (`venda->abaixo = pilha->topo`, `O(1)`), esvazia o carrinho e devolve a venda ao controller via **ponteiro para ponteiro de saída** (`const Venda **venda_criada`), que `view_venda` (`view_json.c`) lê como `const Venda *`.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    T("PilhaVendas.topo") --> V3("Venda #3") --> V2("Venda #2") --> V1("Venda #1") --> N(("NULL"))
    V3 --- IT("itens[0..n-1]<br/>(vetor copiado com malloc)")
```

### 7. Dinheiro em centavos
Todos os preços, custos e totais são `int` em centavos (`R$ 4,99` = `499`), evitando o erro de representação de `float`. Somas acumuladas (`estoque_valor_total`, `pilha_total_vendido`, `total_cabe` em `carrinho.c` e `caixa_finalizar`) usam `long long` e conferem contra `INT_MAX`, porque estouro de `int` com sinal é comportamento indefinido em C. A montagem do JSON usa `Texto` (`api/src/view/texto.c`), um vetor dinâmico que dobra a capacidade com `realloc` (`O(1)` amortizado).

### 8. Ciclo de vida, liberação da memória e caminhos dos ponteiros
A posse de cada bloco alocado é explícita: o **estoque** é dono dos `Produto`; o **carrinho** é dono só dos `ItemCarrinho` (nunca libera `Produto`); a **pilha** é dona das `Venda` e de seus vetores `itens`; a **fila de clientes** é dona dos `Cliente` até `fila_clientes_chamar` transferir a posse ao chamador; o **inventário** é dono só do vetor temporário `itens`. Em `contexto_liberar` (`controller/contexto.c`) e no fim de `main_cli.c`, a liberação segue sempre a ordem segura: **primeiro** quem guarda ponteiros emprestados (histórico, carrinhos, fila de clientes), **depois** a pilha de vendas e **por último** o estoque.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    S(["./build/caixa-api"]) --> C1("Contexto: estoque, carrinho, fila, atendido,<br/>pagamento, vendas, movimentos, historico")
    C1 --> C2("persistencia_carregar + historico_carregar")
    C2 --> L{{"Laço: aceita conexão,<br/>atende, fecha"}}
    L --> L
    L -- "Ctrl+C (SIGINT)" --> F1("contexto_salvar")
    F1 --> F2("contexto_liberar:<br/>historico · atendido · fila · carrinho · vendas · estoque")
    F2 --> F3(["fim, sem vazamento de memória"])
```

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

    subgraph P4["4. Cliente * (transferência de posse — API e CLI)"]
        direction LR
        E1("fila_clientes.c<br/>entrar / chamar") ==>|"Cliente * (posse)"| E2("controller_fila.c / main_cli.c<br/>atendido") --> E3("contexto_encerrar_atendimento<br/>cliente_liberar (free)")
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

---

## Desafio extra — área do gerente (estoque)

Além do caixa de autoatendimento, o projeto entrega uma área completa de gestão de estoque (`/gerente`), construída sobre as mesmas estruturas de dados em C.

### Rotas da API do gerente (`api/src/http/roteador.c`)

| Método e rota | Controller | Função |
|---|---|---|
| `GET /api/resumo` | `controller_estoque.c` | `resumo_obter` |
| `GET /api/produtos` (`?busca=`, `?baixo=0\|1`) | `controller_estoque.c` | `produtos_listar` |
| `GET /api/produtos/:codigo` | `controller_estoque.c` | `produto_obter` |
| `POST /api/produtos` | `controller_estoque.c` | `produto_cadastrar` |
| `PUT /api/produtos/:codigo` | `controller_estoque.c` | `produto_editar` |
| `DELETE /api/produtos/:codigo` | `controller_estoque.c` | `produto_excluir` |
| `POST /api/produtos/:codigo/entrada` | `controller_estoque.c` | `produto_receber` |
| `POST /api/produtos/:codigo/saida` | `controller_estoque.c` | `produto_retirar` |
| `GET /api/movimentacoes` | `controller_estoque.c` | `movimentos_listar` |
| `POST /api/inventario` | `controller_inventario.c` | `inventario_registrar` |

### 1. Resumo do estoque e vendas
`resumo_obter` (`controller_estoque.c`) chama `view_resumo` (`view/view_json.c`), que agrega os indicadores sem modificar nenhum dado: `estoque_valor_total` e `estoque_valor_custo` (`model/produto.c`) percorrem a lista ordenada usando `const Produto *` (somente leitura); `pilha_total_vendido` (`model/venda.c`) soma o faturamento percorrendo a pilha por `const Venda *venda = pilha->topo; venda = venda->abaixo`; e o alerta de estoque baixo usa `estoque_contar_baixo` / `produto_estoque_baixo` (mesma regra exposta como `FiltroProduto` em `filtro_estoque_baixo`).

### 2. Produtos: busca, cadastro, edição e remoção segura
- **Busca e filtros (`produtos_listar`):** em `api/src/model/produto.h`, `typedef int (*FiltroProduto)(const Produto *, const void *contexto)` define um **ponteiro para função** com contexto genérico `const void *`. `filtrar_combinado` (`controller_estoque.c`) combina `filtro_busca` (texto digitado passado via `const void *`) com `filtro_estoque_baixo` ou `filtro_todos`, percorrendo a lista uma única vez com `const Produto *`.
- **Cadastrar e editar (`produto_cadastrar`, `produto_editar`):** `produto_cadastrar` valida (`produto_validar`), aloca com `produto_criar` (`malloc`) e insere mantendo a ordem por código em `estoque_inserir` (dois ponteiros: `anterior` e `atual`; se recusar, o controller dá `free` no nó). `produto_editar` busca o nó e altera nome, preço, mínimo, custo e +18 **direto no nó** via `Produto *` (`produto_atualizar`, `produto_definir_custo`, `produto_definir_restrito_idade`).
- **Remover (`produto_excluir`):** antes de liberar, `carrinho_contem` (`model/carrinho.c`) compara **endereços** (`item->produto == produto`) e devolve `409 EM_USO` se o produto estiver em um carrinho aberto (evita **ponteiro pendurado**). Se estiver livre, `estoque_remover` (`model/produto.c`) usa **ponteiro para ponteiro** (`Produto **elo = &estoque->inicio`) para desligar o primeiro nó ou qualquer nó do meio com `*elo = removido->proximo` e liberar com `free(removido)`.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TD
    I(["Início — estoque_inserir"]) --> P1("anterior = NULL<br/>atual = estoque->inicio")
    P1 --> D1{"atual != NULL e<br/>atual->codigo < novo->codigo?"}
    D1 -- sim --> AV("anterior = atual<br/>atual = atual->proximo") --> D1
    D1 -- não --> D2{"atual != NULL e<br/>códigos iguais?"}
    D2 -- sim --> DUP(["RES_DUPLICADO<br/>chamador continua dono"])
    D2 -- não --> L("novo->proximo = atual")
    L --> D3{"anterior == NULL?"}
    D3 -- "sim (início)" --> H("estoque->inicio = novo")
    D3 -- "não (meio/fim)" --> M("anterior->proximo = novo")
    H --> T("tamanho++")
    M --> T
    T --> OK(["RES_OK"])

    classDef alerta fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    class DUP alerta
```

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart TB
    subgraph ANTES["Antes — Produto **elo aponta para o campo proximo de Água"]
        direction LR
        I1("estoque->inicio") --> A1("Água") --> B1("Café (remover)") --> C1("Pão") --> N1(("NULL"))
    end
    subgraph DEPOIS["Depois — *elo = removido->proximo; free(removido)"]
        direction LR
        I2("estoque->inicio") --> A2("Água") --> C2("Pão") --> N2(("NULL"))
    end
    ANTES --> DEPOIS

    classDef laranja fill:#FFEDD5,stroke:#F97316,stroke-width:2px,color:#16161A
    classDef neutro fill:#FFFFFF,stroke:#64748B,stroke-width:1.5px,color:#16161A
    class B1 laranja
    class I1,A1,C1,I2,A2,C2 neutro
```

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

### 3. Entrada com custo médio ponderado e margem em pontos-base
`produto_receber` (`controller_estoque.c`) chama `produto_entrada_com_custo` (`model/produto.c`), que soma a quantidade direto no nó via `Produto *` e recalcula o custo médio com `custo_medio_ponderado` (soma em `long long` e arredondamento metade para cima; `custo_entrada == 0` preserva o custo anterior). A margem de lucro é calculada em `view_produto` (`view/view_json.c`) em **pontos-base** (`((long long)preco - custo) * 10000LL / preco`, onde `4250` = `42,50%`; quando `custo_centavos == 0`, devolve `null`).

### 4. Saída com motivo
`produto_retirar` (`controller_estoque.c`) exige `motivo` (`avaria`, `vencimento`, `uso_interno` ou `outro`) e aceita `observacao` opcional. A validação é feita por `campo_motivo` (`controller/contexto.c`), que recebe a regra como **ponteiro para função** (`MotivoPermitido`: `motivo_vale_para_saida` ou `motivo_vale_para_inventario`) e devolve o enum pelo **parâmetro de saída** `MotivoMovimento *saida`; só depois chama `produto_saida` (`model/produto.c`).

### 5. Inventário (vetor de ponteiros — valida tudo, depois aplica)
Em `api/src/model/inventario.c` e `controller_inventario.c`, `inventario_preparar` aloca um vetor dinâmico `ItemInventario *itens` (`malloc`), onde cada item guarda um **ponteiro emprestado** `ItemInventario.produto` para o nó no estoque e detecta códigos repetidos comparando **endereços** (`lidos[i].produto == produto`). Se qualquer item falhar, `free(itens)` e nada no estoque muda. Só depois `inventario_aplicar` atualiza `item->produto->quantidade = item->contagem` direto no nó e `inventario_liberar` solta o vetor sem tocar nos produtos.

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    V0("itens[0]<br/>contagem 7 · ant. 10") -- produto --> A1[("nó A1")]
    V1("itens[1]<br/>contagem 5 · ant. 5") -- produto --> B2[("nó B2")]
    V2("itens[2]<br/>contagem 4 · ant. 0") -- produto --> C3[("nó C3")]
    A1 --> B2 --> C3 --> NULL(("NULL"))
```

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

### 6. Movimentações (fila circular de 50) e gravação em disco
`movimentos_listar` (`controller_estoque.c`) lê a **fila circular em vetor fixo** (`Movimento itens[50]`, `api/src/model/movimentacao.c`), sem `malloc`. `fila_adicionar` calcula `(inicio + quantidade) % 50`; quando enche, sobrescreve a mais antiga e avança `inicio` em `O(1)`. `fila_obter_recente` devolve um ponteiro `const Movimento *` emprestado da mais recente para a mais antiga. Para persistir sem perder eventos, `api/src/model/historico.c` reserva espaço em `pendentes` (`realloc`) antes da mutação (`historico_reservar`) e grava em modo append (invertendo a pilha com `const Venda **ordem`).

```mermaid
%%{init: {'theme': 'base', 'themeVariables': {'primaryColor': '#DCFCE7', 'primaryTextColor': '#16161A', 'primaryBorderColor': '#16A34A', 'lineColor': '#4B5563', 'secondaryColor': '#FFEDD5', 'tertiaryColor': '#FAF8F4', 'background': '#FFFFFF', 'clusterBkg': '#FAF8F4', 'clusterBorder': '#CBD5E1', 'edgeLabelBackground': '#FFFFFF'}}}%%
flowchart LR
    subgraph vet["Fila circular (exemplo com 5 posições)"]
      direction LR
      p0("0: E") --- p1("1: F") --- p2("2: B ← inicio") --- p3("3: C") --- p4("4: D")
    end
```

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

---

## Estruturas de dados

| Estrutura | Arquivo (`api/src/`) | Operações principais | Custo |
|---|---|---|---|
| Lista simplesmente encadeada ordenada | `model/produto.c` (`Estoque`) | `estoque_inserir`, `estoque_buscar` (parada antecipada), `estoque_remover` (`Produto **`) | `O(n)` |
| Lista encadeada com ponteiros emprestados | `model/carrinho.c` (`Carrinho`) | `carrinho_adicionar`, `carrinho_inserir_em`, `carrinho_remover_em`, `carrinho_contem` | `O(n)` (sem deslocar nós); `carrinho_vazio` `O(1)` |
| Fila dinâmica (FIFO) com `inicio` e `fim` | `model/fila_clientes.c` (`FilaClientes`) | `fila_clientes_entrar`, `fila_clientes_chamar`, `fila_clientes_proximo`, `fila_clientes_vazia` | `O(1)` |
| Pilha encadeada (LIFO) | `model/venda.c` (`PilhaVendas`) | `pilha_empilhar` (push), `pilha_topo` (peek) | `O(1)` |
| Vetor dinâmico de cópias (`malloc`) | `model/venda.c` (`Venda.itens`) | cópia dos itens em `venda_criar` (`O(k)`), leitura por índice | `O(1)` por item |
| Fila circular em vetor fixo (50) | `model/movimentacao.c` (`FilaMovimentos`) | `fila_adicionar`, `fila_registrar`, `fila_obter_recente` | `O(1)` |
| Vetor dinâmico que dobra (`realloc`) | `view/texto.c` (`Texto`) e `model/historico.c` | `texto_anexar`, `historico_reservar` / `historico_registrar` | `O(1)` amortizado |
| Vetor dinâmico de ponteiros para nós | `model/inventario.c` (`Inventario`) | `inventario_preparar` (`O(k·n)`), `inventario_aplicar` (`O(k)`) | `O(k·n)` / `O(k)` |
| Máquina de estados (`enum`) | `model/pagamento.c` (`Pagamento`) | `pagamento_solicitar`, `pagamento_aprovar`, `pagamento_recusar`, `pagamento_desistir` | `O(1)` (solicitar/aprovar percorrem carrinho: `O(k)`) |
| Algoritmo guloso | `model/venda.c` (`troco_decompor`) | decomposição em 13 cédulas/moedas do Real | `O(1)` (13 denominações fixas) |
| Ponteiro para função | `http/roteador.c`, `model/produto.h`, `controller/contexto.h` | tabela de 25 rotas (`Acao`), `FiltroProduto`, `MotivoPermitido` | despacho direto |

---

## Limites conhecidos

- **Um totem / uma thread:** o servidor HTTP atende uma requisição por vez, escuta apenas em `127.0.0.1` e não tem autenticação.
- **Simulação:** cartão, Pix e liberação do atendente (+18) são simulações locais (sem banco, Pix real ou login); o estado de pagamento pendente não é salvo entre reinícios.
- **Persistência sem transação global:** estoque (`.csv` via `.tmp` + `rename`), vendas (`.vendas.csv` append) e movimentos (`.movimentos.csv` append) são gravados separadamente; se o disco falhar, a operação vale na memória, a API devolve um aviso e tenta regravar depois.
