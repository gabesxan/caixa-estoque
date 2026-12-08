# Estruturas de dados do Bip!

Este documento explica, para quem estuda Estrutura de Dados, **onde** e **por quê** cada estrutura aparece no código em C. Todos os arquivos citados ficam em `api/src/`.

| Estrutura | Onde | Para quê | Custo das operações principais |
|---|---|---|---|
| Lista simplesmente encadeada **ordenada** | `model/produto.c` (`Estoque`) | Guardar os produtos do estoque em ordem de código | inserir O(n), buscar O(n) com parada antecipada, remover O(n) |
| Lista encadeada com **ponteiros para nós de outra lista** | `model/carrinho.c` (`Carrinho`) | Itens da compra apontam para o produto do estoque, sem copiar | adicionar O(n), total O(n) |
| **Fila** (FIFO) dinâmica encadeada, com ponteiros `inicio` e `fim` | `model/fila_clientes.c` (`FilaClientes`) | Clientes esperando o caixa; cada um com o próprio carrinho | entrar O(1), chamar O(1), próximo O(1), vazia O(1) |
| Carrinho: **inserir e remover em qualquer posição** | `model/carrinho.c` (`carrinho_inserir_em`, `carrinho_remover_em`) | Colocar ou tirar item em qualquer ponto antes de pagar | O(n) (valida limites/duplicata e percorre até `p`; não desloca nenhum item) |
| **Pilha** (LIFO) encadeada | `model/venda.c` (`PilhaVendas`) | Histórico de vendas, a mais recente no topo | empilhar O(1), topo O(1) |
| **Vetor dinâmico** (malloc de n posições) | `model/venda.c` (`Venda.itens`) | Cópia fixa dos itens no momento da venda | acesso O(1) |
| **Fila circular** em vetor fixo | `model/movimentacao.c` (`FilaMovimentos`) | Últimas 50 movimentações; a mais antiga sai quando enche | registrar O(1), consultar O(1) |
| **Vetor que cresce** com `realloc` (dobra a capacidade) | `view/texto.c` (`Texto`) | Montar a resposta JSON sem saber o tamanho antes | anexar O(1) amortizado |
| **Ponteiro para função** | `model/produto.h` (`FiltroProduto`) e `http/roteador.c` | Filtros de busca e tabela de rotas da API | — |
| **Algoritmo guloso** | `model/venda.c` (`troco_decompor`) | Troco com o menor número de cédulas e moedas | O(k), k = 13 valores |
| **Vetor de ponteiros para nós** (malloc) | `model/inventario.c` (`Inventario`) | Validar todas as contagens antes de mudar o estoque | preparar O(k·n), aplicar O(k) |
| **Máquina de estados** (`enum`) | `model/pagamento.c` (`Pagamento`) | Pagamento de cartão/Pix: nenhum, pendente, recusado | cada transição O(1) |
| **Vetor que cresce** de eventos pendentes | `model/historico.c` (`Historico.pendentes`) | Guardar o que ainda não foi gravado no disco | registrar O(1) amortizado |
| **Média ponderada** em inteiros | `model/produto.c` (`custo_medio_ponderado`) | Custo médio de cada produto após uma entrada | O(1) |

## 1. Lista encadeada ordenada — o estoque

Cada produto é um **nó** criado com `malloc`. O nó guarda os dados e um ponteiro `proximo` para o nó seguinte. A lista fica sempre em ordem crescente de código.

```mermaid
flowchart LR
    E["Estoque<br/>inicio · tamanho=3"] --> A["7891000100103<br/>Água mineral<br/>proximo"]
    A --> B["7891000200202<br/>Café torrado<br/>proximo"]
    B --> C["7891000300301<br/>Pão de queijo<br/>proximo"]
    C --> N((NULL))
```

![Lista encadeada ordenada — estoque](imagens/diagramas/ed-01-lista-estoque.png)

### Inserir mantendo a ordem (`estoque_inserir`)

Usa dois ponteiros, `anterior` e `atual`, que andam juntos até achar o lugar do novo nó.

```mermaid
flowchart TD
    I([Início]) --> P1["anterior = NULL<br/>atual = estoque->inicio"]
    P1 --> D1{"atual != NULL e<br/>atual->codigo < novo->codigo?"}
    D1 -- sim --> AV["anterior = atual<br/>atual = atual->proximo"] --> D1
    D1 -- não --> D2{"atual != NULL e<br/>códigos iguais?"}
    D2 -- sim --> DUP([RES_DUPLICADO<br/>nó não é inserido])
    D2 -- não --> L["novo->proximo = atual"]
    L --> D3{"anterior == NULL?"}
    D3 -- "sim (entra no início)" --> H["estoque->inicio = novo"]
    D3 -- "não (meio ou fim)" --> M["anterior->proximo = novo"]
    H --> T["tamanho++"]
    M --> T
    T --> OK([RES_OK])
```

![Inserir mantendo a ordem (estoque_inserir)](imagens/diagramas/ed-02-inserir-ordenado.png)

### Remover com ponteiro para ponteiro (`estoque_remover`)

Em vez de `anterior`, a remoção usa `Produto **elo`: um ponteiro para **o campo que aponta para o nó**. No começo ele aponta para `estoque->inicio`; depois para o `proximo` de cada nó. Assim, remover no início ou no meio é a mesma linha: `*elo = removido->proximo`.

```mermaid
flowchart LR
    subgraph Antes
      I1["estoque->inicio"] --> A1[Água] --> B1["Café (remover)"] --> C1[Pão] --> N1((NULL))
    end
    subgraph Depois
      I2["estoque->inicio"] --> A2[Água] --> C2[Pão] --> N2((NULL))
    end
```

![Remover com ponteiro para ponteiro (estoque_remover)](imagens/diagramas/ed-03-remover-ponteiro-duplo.png)

```c
Produto **elo = &estoque->inicio;          /* aponta para o ponteiro do 1º nó */
while (*elo != NULL && strcmp((*elo)->codigo, codigo) < 0)
    elo = &(*elo)->proximo;                /* passa a apontar o "proximo" do nó */
Produto *removido = *elo;
*elo = removido->proximo;                  /* religa a lista pulando o nó */
free(removido);
```

## 2. Carrinho: ponteiros para nós de outra lista

O item do carrinho **não copia** o produto: guarda o **endereço** do nó que está no estoque. Se o preço mudar no estoque, o carrinho já vê o preço novo.

```mermaid
flowchart LR
    CR["Carrinho.inicio"] --> I1["Item<br/>produto=* · qtd=2"] --> I2["Item<br/>produto=* · qtd=1"] --> NC((NULL))
    ES["Estoque.inicio"] --> P1[Água] --> P2[Café] --> P3[Pão] --> NE((NULL))
    I1 -. aponta .-> P1
    I2 -. aponta .-> P3
```

![Carrinho: ponteiros para nós de outra lista](imagens/diagramas/ed-04-carrinho-ponteiros.png)

**Cuidado (ponteiro pendurado / dangling pointer):** se o produto `Água` fosse removido do estoque com `free` enquanto o item ainda aponta para ele, o item passaria a apontar para memória liberada. Por isso o controller chama `carrinho_contem()` (que compara **endereços**) antes de remover e devolve `409 EM_USO`.

### Inserir e remover em qualquer posição (`carrinho_inserir_em` e `carrinho_remover_em`)

Usando `ItemCarrinho **elo = elo_da_posicao(carrinho, posicao)`, inserir ou remover na posição `0` ou no meio da lista executa exatamente a mesma troca de ponteiros, sem deslocar os outros itens:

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

## 3. Venda: cópia em vetor dinâmico + pilha

Na hora do pagamento, os itens do carrinho são **copiados** para um vetor `ItemVenda *itens = malloc(n * sizeof *itens)`. O histórico não pode mudar se depois o preço mudar — por isso aqui é cópia, e no carrinho é ponteiro.

As vendas ficam numa **pilha**: cada venda nova vira o topo e aponta para a anterior (`abaixo`). Percorrer do topo para baixo já dá a ordem "mais recentes primeiro", que é a que a tela mostra.

```mermaid
flowchart TD
    T["PilhaVendas.topo"] --> V3["Venda #3"] --> V2["Venda #2"] --> V1["Venda #1"] --> N((NULL))
    V3 --- IT["itens[0..n-1]<br/>(vetor copiado)"]
```

![Venda: cópia em vetor dinâmico e pilha](imagens/diagramas/ed-05-pilha-vendas.png)

## 4. Fila circular — movimentações

Vetor fixo de 50 posições, com `inicio` (a mais antiga) e `quantidade`. A próxima posição livre é `(inicio + quantidade) % 50`. Quando enche, a nova movimentação sobrescreve a mais antiga e `inicio` anda uma casa. Nunca precisa de `malloc` nem de deslocar elementos.

```mermaid
flowchart LR
    subgraph vet["vetor de 5 posições (exemplo)"]
      direction LR
      p0["0: E"] --- p1["1: F"] --- p2["2: B ← inicio"] --- p3["3: C"] --- p4["4: D"]
    end
```

![Fila circular — movimentações](imagens/diagramas/ed-06-fila-circular.png)

Para ler da **mais recente** para a mais antiga (`fila_obter_recente(i)`): posição `(inicio + quantidade - 1 - i) % CAPACIDADE`.

## 5. Vetor que cresce — `Texto`

A resposta JSON é montada pedaço por pedaço. Quando o texto não cabe, a capacidade **dobra** com `realloc` (16 → 32 → 64 …). Dobrar faz com que, somando todas as cópias, cada caractere seja copiado em média um número constante de vezes: custo **O(1) amortizado** por anexo.

## 6. Ponteiro para função

- **Filtros:** `typedef int (*FiltroProduto)(const Produto *, const void *contexto);`. A mesma função de listagem recebe `filtro_todos`, `filtro_busca` ou `filtro_estoque_baixo` e não precisa de `if` para cada caso.
- **Rotas:** a tabela de rotas em `http/roteador.c` liga cada método + caminho a uma função do controller. Adicionar uma rota é adicionar uma linha na tabela.

## 7. Troco guloso

Para R$ 37,45 de troco, o algoritmo pega sempre a maior cédula/moeda que cabe: 20 + 10 + 5 + 2 + 0,25 + 0,10 + 0,10. Com os valores do Real, o guloso dá o menor número de peças.

```mermaid
flowchart TD
    S([troco em centavos]) --> L{"para cada valor<br/>20000 … 1"}
    L --> Q["quantidade[i] = troco / valor<br/>troco = troco % valor"]
    Q --> L
    L -- acabou --> F([quantidades preenchidas])
```

![Algoritmo guloso do troco](imagens/diagramas/ed-07-troco-guloso.png)

## 8. Dinheiro em centavos

Todos os valores são `int` em centavos (`R$ 4,99` = `499`). `float` não representa 0,1 exatamente, e somas de preços acumulariam erro. Somas grandes usam `long long` e são checadas contra `INT_MAX`, porque estouro de `int` com sinal é comportamento indefinido em C.

## 9. Inventário: vetor de ponteiros para nós do estoque

```c
typedef struct {
    Produto *produto;     /* nó do estoque (emprestado, não liberamos) */
    int contagem;         /* quantidade contada na prateleira          */
    int saldo_anterior;   /* quantidade do sistema antes do ajuste     */
} ItemInventario;

typedef struct {
    ItemInventario *itens; /* vetor com malloc; NULL quando vazio */
    int quantidade;
} Inventario;
```

Igual ao carrinho, cada item **aponta** para o nó da lista do estoque, sem copiar o produto. O trabalho é feito em dois passos:

1. `inventario_preparar` lê o texto `codigo:contagem,...`, procura cada nó e preenche o vetor. Se qualquer item falhar, libera o vetor e devolve o erro: **o estoque não mudou**.
2. `inventario_aplicar` só roda depois que tudo deu certo e troca as quantidades pelos ponteiros. Esse passo não falha.

Para achar código **repetido**, o programa compara o **endereço** do nó (`itens[i].produto == itens[j].produto`): dois itens com o mesmo endereço são o mesmo produto.

```mermaid
flowchart LR
    V0["itens[0]<br/>contagem 7<br/>anterior 10"] -- produto --> A1[("nó A1")]
    V1["itens[1]<br/>contagem 5<br/>anterior 5"] -- produto --> B2[("nó B2")]
    V2["itens[2]<br/>contagem 4<br/>anterior 0"] -- produto --> C3[("nó C3")]
    A1 --> B2 --> C3 --> NULL([NULL])
```

![Inventário: vetor de ponteiros para nós](imagens/diagramas/ed-08-inventario-vetor.png)

## 10. Máquina de estados do pagamento

O estado é um `enum` (`PAGAMENTO_NENHUM`, `PAGAMENTO_PENDENTE`, `PAGAMENTO_RECUSADO`) dentro de `Pagamento`. Cada função só aceita a transição permitida a partir do estado atual e devolve um `Resultado` de erro nos outros casos, sem mudar nada. O diagrama está em [fluxogramas.md, seção 7](fluxogramas.md#7-pagamento-simulado-com-estados-cartão-e-pix).

A aprovação recebe `const Venda **venda_criada`: um **ponteiro para ponteiro**, para a função devolver ao controller o endereço da venda que acabou de empilhar.

## 11. Histórico em disco: vetor de pendências + arquivos append

A fila circular (seção 4) guarda só as **últimas 50** para mostrar na tela. Para não perder nada que ainda precisa ir ao disco, `Historico` tem um vetor próprio, `pendentes`, que cresce com `realloc`.

- **Reservar antes de mudar:** antes de uma operação, `historico_reservar` garante espaço para os eventos. Se faltar memória, a operação é recusada **antes** de alterar o estoque.
- **Append:** vendas e movimentos são acrescentados no fim do arquivo. Só depois de `fflush`, `ferror` e `fclose` darem certo o vetor de pendências é esvaziado.
- **Ao ligar:** as vendas completas do arquivo voltam para a pilha e os últimos 50 movimentos voltam para a fila.

## 12. Custo médio ponderado

Quando entra mercadoria com custo, o novo custo médio é:

```text
custo_novo = (qtd_antes × custo_antes + qtd_entrada × custo_entrada) / (qtd_antes + qtd_entrada)
```

Tudo em centavos inteiros, com a soma em `long long` e arredondamento para o inteiro mais próximo (meio para cima). Exemplo: 10 unidades a R$ 2,00 + 10 a R$ 3,00 → custo médio R$ 2,50. Custo `0` significa "não informado" e não altera a média. A margem sai em pontos-base: `(preço − custo) × 10000 / preço` (4250 = 42,50%).

---

## 13. Mapa dos ponteiros: onde e por quê

Resumo de **todos os tipos de ponteiro** usados na API em C, com o arquivo, a linha conferida e o motivo.

| # | Tipo de ponteiro | Onde | Para quê |
|---|---|---|---|
| 1 | **Ponteiro para nó** (`Produto *proximo`) | `model/produto.h:43` | Encadear a lista ordenada do estoque; cada nó é alocado com `malloc` e liberado com `free` |
| 2 | **Ponteiro para ponteiro** (`Produto **elo`) | `model/produto.c:310` | Remover do estoque sem caso especial para o primeiro nó: `*elo = removido->proximo` |
| 3 | **Ponteiro para ponteiro** no carrinho (`ItemCarrinho **fim`, `**elo`) | `model/carrinho.c:73`, `:109` e `:140` | Inserir no fim, inserir/remover em qualquer posição e remover por código com o mesmo truque do elo |
| 4 | **Ponteiro emprestado** (item aponta para o nó do estoque) | `model/carrinho.c:67` e `:171` | O carrinho não copia o produto: usa o endereço; o preço fica sempre atualizado |
| 5 | **Comparação de endereços** (identidade) | `model/carrinho.c:198` (`carrinho_contem`) e `model/inventario.c:56` | Saber se é *o mesmo* produto: evita ponteiro pendurado (409 `EM_USO`) e contagem repetida no inventário |
| 6 | **Vetor de ponteiros para nós** | `model/inventario.h:32` | Validar todas as contagens antes; depois aplicar direto nos nós, sem buscar de novo |
| 7 | **Ponteiro na pilha** (`Venda *topo`, `*abaixo`) | `model/venda.h:41` e `:45` | Pilha encadeada de vendas; `pilha_topo` é O(1) |
| 8 | **Vetor dinâmico** (`ItemVenda *itens = malloc(...)`) | `model/venda.c:55` | Copiar os itens no momento da venda, do tamanho exato |
| 9 | **`realloc` em buffer que cresce** | `view/texto.c:50` e `model/historico.c:255` | JSON de tamanho desconhecido e fila de pendências de gravação; dobra a capacidade (O(1) amortizado) |
| 10 | **Vetor de ponteiros `const`** (`const Venda **ordem`) | `model/historico.c:287` | Inverter a pilha para gravar as vendas em ordem, sem copiar nenhuma venda |
| 11 | **Ponteiro para função: rotas** (`Acao`) | `http/roteador.h:8` | Tabela com 22 rotas; criar rota é acrescentar uma linha |
| 12 | **Ponteiro para função: filtros** (`FiltroProduto`) | `model/produto.h:53` | Mesma busca serve para "todos", "por texto" e "estoque baixo" |
| 13 | **Ponteiro para função: regras de motivo** (`MotivoPermitido`) | `controller/contexto.h:53` | Uma função lê o motivo; a regra (saída ou inventário) vem como parâmetro |
| 14 | **`void *` genérico** (`const void *contexto`) | `model/produto.h:53` | O filtro recebe dados de qualquer tipo (ex.: o texto da busca) |
| 15 | **Parâmetro de saída** (`int *saida`, `MotivoMovimento *saida`) | `http/formulario.c:107`, `controller/contexto.h:58` | A função devolve o código de erro no retorno e o valor pelo ponteiro |
| 16 | **Ponteiro para ponteiro de saída** (`const Venda **venda_criada`) | `model/caixa.h:32` | Devolver ao controller o endereço da venda recém-empilhada |
| 17 | **Ponteiro de fim do `strtol`** (`char *fim`) | `http/formulario.c:115` | Detectar sobra de caracteres (`"12abc"` é recusado) |
| 18 | **Aritmética de ponteiro em texto** (`strchr`, `++digito`) | `http/roteador.c:68`, `http/formulario.c:82` | Cortar caminho e corpo da requisição sem copiar a string |
| 19 | **Estado passado por ponteiro** (`Contexto *`) | `main.c:31-32`, `controller/*` | Um único estado da aplicação, sem variável global |
| 20 | **`const` em ponteiros** (`const Produto *`, `const Requisicao *`) | em todo o código | Deixar claro quem só lê e quem pode alterar |
| 21 | **`argv` (`char **`)** | `main.c:17` | Porta e caminhos dos arquivos vindos da linha de comando |
| 22 | **Fila com dois ponteiros** (`Cliente *inicio`, `*fim`) | `model/fila_clientes.h:46-47` | Entrar e chamar em O(1); `fila_clientes_chamar` passa a posse do nó para quem chamou |

### Fila de clientes e transferência de posse (`model/fila_clientes.c`)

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

### Como os ponteiros passam de um arquivo para outro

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

**Posse da memória (quem dá `free`):** o estoque é dono dos nós de produto, o carrinho é dono só dos seus itens (o produto é emprestado), a pilha é dona das vendas, a fila de clientes é dona dos nós até `fila_clientes_chamar` transferir a posse ao chamador, e o vetor do inventário só empresta. `contexto_liberar` solta tudo na ordem certa: primeiro as referências, depois os produtos e as vendas. Os testes rodam com AddressSanitizer para pegar vazamento, uso depois do `free` e acesso fora do vetor.
