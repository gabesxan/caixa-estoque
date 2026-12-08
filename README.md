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

- **API em C (`api/src/`):** `http/servidor.c` (sockets POSIX) e `http/roteador.c` (tabela de 22 rotas por ponteiro para função `Acao`) despacham para os `controller/*.c`; os controllers chamam o `model/*.c` (onde moram as estruturas de dados e regras, sem saber de HTTP) e pedem à `view/view_json.c` + `view/texto.c` o JSON de resposta. Todo o estado vive em um único `Contexto` criado em `main.c` e passado por ponteiro (`Contexto *`), sem variáveis globais.
- **Front-end (`web/src/`):** `models/` (tipos e funções puras), `services/api.ts` (único arquivo com `fetch`), `controllers/` (hooks `useCaixa` e `useEstoque`) e `views/` (páginas e componentes).

![Arquitetura MVC (visão geral)](docs/imagens/diagramas/fluxo-01-arquitetura-mvc.png)

---

## Como o código funciona

Cada bloco abaixo mostra o que acontece no sistema, quais funções e arquivos executam e qual conceito de ponteiro está aplicado ali.

### 1. Fila de clientes
Em `api/src/model/fila_clientes.c` e `api/src/main_cli.c`, os clientes aguardam em uma **fila FIFO dinâmica** com dois ponteiros na struct `FilaClientes`: `inicio` (saída) e `fim` (entrada). `fila_clientes_entrar` aloca um `Cliente` com `malloc` (já com o próprio `Carrinho`), liga em `fila->fim->proximo` em `O(1)` e devolve o endereço emprestado via **parâmetro de saída de ponteiro para ponteiro** (`const Cliente **entrou`) para exibir a senha. `fila_clientes_chamar` desliga `fila->inicio` em `O(1)`, zera `proximo` e **transfere a posse do nó** para `demo->atendido` em `main_cli.c`, que só devolve a memória em `cliente_liberar`.

![Fila de clientes: enqueue, dequeue e transferência de posse](docs/imagens/diagramas/fluxo-11-fila-clientes.png)

### 2. Bipar e buscar no estoque
Ao bipar um código, `carrinho_incluir` (`api/src/controller/controller_caixa.c`) valida o dígito verificador EAN-8/EAN-13 com `codigo_conferir_ean` e chama `estoque_buscar` (`api/src/model/produto.c`). O estoque é uma lista encadeada ordenada por código: o ponteiro `atual` avança seguindo `atual->proximo` e **para cedo** assim que `strcmp(atual->codigo, codigo) > 0`. Se encontrar, devolve um **ponteiro emprestado** (`Produto *`) diretamente para o nó dentro da lista, sem copiar a struct.

### 3. Carrinho: inserir e remover por posição e ponteiro emprestado
Em `api/src/model/carrinho.c`, cada `ItemCarrinho` guarda `Produto *produto` (o endereço do nó do estoque, não uma cópia). Assim, qualquer edição de preço ou saldo no estoque aparece imediatamente no carrinho. Para adicionar no fim (`carrinho_adicionar`), inserir em qualquer índice (`carrinho_inserir_em`) ou remover de qualquer índice (`carrinho_remover_em`), o código usa **ponteiro para ponteiro** (`ItemCarrinho **elo`, retornado por `elo_da_posicao`), que aponta para `&carrinho->inicio` ou para `&anterior->proximo`. Trocar o elo na posição `0` ou no meio da lista usa as mesmas duas linhas (`novo->proximo = *elo; *elo = novo`), sem deslocar nenhum item e sem caso especial para a cabeça da lista.

![Carrinho inserindo e removendo em qualquer posição](docs/imagens/diagramas/fluxo-12-carrinho-posicao.png)

### 4. Produto +18 e atendente
A flag `restrito_idade` fica no `Produto` (compartilhado no estoque), mas a flag `liberado` fica em cada `ItemCarrinho`. Como `item->produto` é um ponteiro emprestado, `carrinho_pendente_atendente` (`api/src/model/carrinho.c`) segue `item->produto->restrito_idade` e bloqueia o pagamento se algum item +18 tiver `liberado == 0`. Guardar `liberado` no item evita que a liberação "vaze" para o próximo cliente e garante que um novo item +18 bipado depois volte a exigir `carrinho_liberar_atendente` (`controller_atendente.c`).

### 5. Pagamento e troco
Em dinheiro, `carrinho_pagar` (`controller_caixa.c`) chama `caixa_finalizar` (`api/src/model/caixa.c`) direto. Em cartão e Pix, `api/src/model/pagamento.c` controla uma máquina de estados (`PAGAMENTO_NENHUM` → `PAGAMENTO_PENDENTE` → `PAGAMENTO_RECUSADO` ou `NENHUM`), passada por ponteiro (`&contexto->pagamento`): enquanto `PENDENTE`, `pagamento_permitir_edicao` trava edições no carrinho (`409`). Quando há troco em dinheiro, `troco_decompor` (`api/src/model/venda.c`) aplica o **algoritmo guloso** sobre as 13 denominações do Real (`VALORES_TROCO`), preenchendo o vetor de saída `quantidades[13]` em `O(1)`.

### 6. Venda, recibo e pilha
`caixa_finalizar` (`api/src/model/caixa.c`) valida tudo **antes** de alterar qualquer estrutura (carrinho vazio, +18, estoque de cada item, overflow de total e valor recebido). Só então `venda_criar` (`api/src/model/venda.c`) aloca uma `Venda` e um **vetor dinâmico** `ItemVenda *itens = malloc(qtd * sizeof *itens)`, **copiando** código, nome e preço com `strcpy` para que o recibo nunca mude se o produto for editado depois. Em seguida baixa `item->produto->quantidade`, empilha com `pilha_empilhar` (`venda->abaixo = pilha->topo`, `O(1)`), esvazia o carrinho e devolve a venda ao controller via **ponteiro para ponteiro de saída** (`const Venda **venda_criada`), que `view_venda` (`view_json.c`) lê como `const Venda *`.

### 7. Movimentações (fila circular)
`api/src/model/movimentacao.c` mantém as últimas 50 operações em uma **fila circular em vetor fixo** (`Movimento itens[50]`), sem `malloc`. `fila_adicionar` calcula `(inicio + quantidade) % 50`; quando enche, sobrescreve a mais antiga e avança `inicio` em `O(1)`. `fila_obter_recente` lê da mais nova para a mais antiga devolvendo um ponteiro `const Movimento *` emprestado para dentro do vetor. Para não perder eventos no disco, `api/src/model/historico.c` mantém um vetor dinâmico `pendentes` (`realloc`) reservado **antes** da mutação (`historico_reservar`) e gravado em modo append.

### 8. Remover produto (`Produto **elo` e `carrinho_contem`)
Como o carrinho guarda ponteiros para nós do estoque, liberar um produto que está no carrinho criaria um **ponteiro pendurado (dangling pointer)**. Por isso `produto_excluir` (`controller_estoque.c`) chama `carrinho_contem` (`carrinho.c`), que compara **endereços** (`item->produto == produto`) e devolve `409 EM_USO` se houver referência ativa. Se ninguém aponta, `estoque_remover` (`produto.c`) usa **ponteiro para ponteiro** (`Produto **elo = &estoque->inicio`) para desligar o primeiro nó ou qualquer nó do meio com `*elo = removido->proximo` e liberar com `free(removido)`.

![Remover com ponteiro para ponteiro (estoque_remover)](docs/imagens/diagramas/ed-03-remover-ponteiro-duplo.png)

### 9. Catálogo e filtros (ponteiro para função e `void *`)
Em `api/src/model/produto.h`, `typedef int (*FiltroProduto)(const Produto *, const void *contexto)` define um **ponteiro para função** com contexto genérico `const void *`. Em `produtos_listar` (`controller_estoque.c`), `filtrar_combinado` combina `filtro_busca` (recebendo o texto da busca como `void *`) e `filtro_estoque_baixo` ou `filtro_todos`, permitindo percorrer a lista uma única vez com `const Produto *` (somente leitura) sem `if` espalhado pelo model. O mesmo conceito de ponteiro para função (`typedef void (*Acao)(...)`) alimenta a tabela de 22 rotas em `http/roteador.c`.

### 10. Entrada e saída de mercadoria
`produto_entrada_com_custo` (`api/src/model/produto.c`) atualiza o saldo direto no nó via `Produto *` e recalcula o custo médio ponderado com `custo_medio_ponderado` (usando `long long` e arredondamento metade para cima). Na saída manual (`produto_retirar` em `controller_estoque.c`), a leitura do campo obrigatório `motivo` é feita por `campo_motivo` (`controller/contexto.c`), que recebe a regra de validação como **ponteiro para função** (`MotivoPermitido`: `motivo_vale_para_saida` ou `motivo_vale_para_inventario`) e devolve o enum pelo **parâmetro de saída** `MotivoMovimento *saida`.

### 11. Inventário (vetor de ponteiros)
Em `api/src/model/inventario.c`, o ajuste em lote segue o padrão **validar tudo, depois aplicar**. `inventario_preparar` aloca um vetor dinâmico `ItemInventario *itens` (`malloc`), onde cada posição guarda um **ponteiro emprestado** `Produto *produto` para o nó no estoque e detecta códigos repetidos comparando endereços (`lidos[i].produto == produto`). Se qualquer item falhar, dá `free(itens)` e nada no estoque muda. Só depois `inventario_aplicar` percorre o vetor gravando `item->produto->quantidade = item->contagem` e `inventario_liberar` solta o vetor sem tocar nos produtos.

### 12. Dinheiro em centavos
Todos os preços, custos e totais são `int` em centavos (`R$ 4,99` = `499`), evitando o erro de representação de `float`. Somas acumuladas (`estoque_valor_total`, `pilha_total_vendido`, `total_cabe` em `carrinho.c` e `caixa_finalizar`) usam `long long` e conferem contra `INT_MAX`, porque estouro de `int` com sinal é comportamento indefinido em C. A montagem do JSON usa `Texto` (`api/src/view/texto.c`), um vetor dinâmico que dobra a capacidade com `realloc` (`O(1)` amortizado).

### 13. Liberação da memória e caminhos dos ponteiros
A posse de cada bloco alocado é explícita: o **estoque** é dono dos `Produto`; o **carrinho** é dono só dos `ItemCarrinho` (nunca libera `Produto`); a **pilha** é dona das `Venda` e de seus vetores `itens`; a **fila de clientes** é dona dos `Cliente` até `fila_clientes_chamar` transferir a posse ao chamador; o **inventário** é dono só do vetor temporário `itens`. Em `contexto_liberar` (`controller/contexto.c`) e no fim de `main_cli.c`, a liberação segue sempre a ordem segura: **primeiro** quem guarda ponteiros emprestados (histórico, carrinhos, fila de clientes), **depois** a pilha de vendas e **por último** o estoque.

![Caminhos dos ponteiros entre arquivos](docs/imagens/diagramas/fluxo-14-ponteiros-arquivos.png)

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
| Ponteiro para função | `http/roteador.c`, `model/produto.h`, `controller/contexto.h` | tabela de 22 rotas (`Acao`), `FiltroProduto`, `MotivoPermitido` | despacho direto |

---

## Limites conhecidos

- **Um totem / uma thread:** o servidor HTTP atende uma requisição por vez, escuta apenas em `127.0.0.1` e não tem autenticação.
- **Simulação:** cartão, Pix e liberação do atendente (+18) são simulações locais (sem banco, Pix real ou login); o estado de pagamento pendente não é salvo entre reinícios.
- **Persistência sem transação global:** estoque (`.csv` via `.tmp` + `rename`), vendas (`.vendas.csv` append) e movimentos (`.movimentos.csv` append) são gravados separadamente; se o disco falhar, a operação vale na memória, a API devolve um aviso e tenta regravar depois.
