# Bip! — Caixa de autoatendimento e Estoque

Projeto didático para a disciplina de **Estrutura de Dados**: um totem de autoatendimento de mercadinho e uma área de estoque para o gerente.

- **API em C** (C11, sem bibliotecas externas), organizada em **MVC**, usando **ponteiros** e as estruturas clássicas: lista encadeada ordenada, pilha, fila circular, vetor dinâmico e ponteiro para função.
- **Front-end em React + TypeScript**, também organizado em MVC.
- Todo o código está **comentado em português**.

## Prova Prática 02 — Estrutura de Dados

- **Aluno:** Gabriel Bizerra
- **ED implementada:** **Listas** (lista simplesmente encadeada dinâmica, com `malloc`/`free` e ponteiros), usadas também como **Fila** e **Pilha**:
  - **Fila de clientes** esperando o caixa (FIFO dinâmica): `api/src/model/fila_clientes.h` e `fila_clientes.c`;
  - **Carrinho** com inserir e remover em **qualquer posição**: `api/src/model/carrinho.h` e `carrinho.c`;
  - **Estoque** em lista encadeada ordenada: `api/src/model/produto.h` e `produto.c`;
  - **Pilha de vendas** (LIFO): `api/src/model/venda.h` e `venda.c`.
- **Aplicação prática:** Caixa de Supermercado Automatizado com Carrinho de Compras. Os clientes esperam numa fila, cada um tem o próprio carrinho, e no caixa os itens podem ser inseridos ou removidos em qualquer posição antes do pagamento.
- **Funções essenciais da fila de clientes:** criar (`fila_clientes_iniciar`), inserir (`fila_clientes_entrar`, enqueue), remover (`fila_clientes_chamar`, dequeue), consultar (`fila_clientes_proximo`, front), verificar se está vazia (`fila_clientes_vazia`) e liberar (`fila_clientes_liberar`).
- **Funções essenciais do carrinho:** criar (`carrinho_iniciar`), inserir (`carrinho_inserir_em`, `carrinho_adicionar`), remover (`carrinho_remover_em`, `carrinho_remover`), consultar (`carrinho_buscar`), verificar se está vazio (`carrinho_vazio`) e liberar (`carrinho_esvaziar`).
- **Mapa de todos os ponteiros usados:** seção 13 de [docs/estruturas-de-dados.md](docs/estruturas-de-dados.md).

### Modalidade 1 — demonstração no terminal

```sh
make -C api cli      # compila api/src/main_cli.c e abre o menu
```

O menu mostra a estrutura de dados que agiu em cada passo: `[FILA] enqueue Maria (senha 1)`, `[LISTA] 2 x Coca-Cola 3L inserido na posição 0`, `[PILHA] push venda #1`, `[GULOSO] troco R$ 13,53: ...`. A demonstração só lê o arquivo `api/data/produtos-demo.csv` (65 produtos reais) e libera toda a memória ao sair.

Roteiro de 2 minutos (digite a sequência no menu):

| Passo | Digite | O que mostra |
|---|---|---|
| 1 | `1`, `Maria`, depois `1`, `João` | Enqueue: dois clientes entram na fila |
| 2 | `2` | A fila percorrida pelos ponteiros: Maria, João |
| 3 | `3` | Dequeue: Maria vai ao caixa |
| 4 | `4`, `7894900011517` | Bipa a Coca-Cola 2L (fim da lista) |
| 5 | `4`, `7896045523412` | Bipa a Heineken: item +18 bloqueado |
| 6 | `5`, `7894900027037`, `0`, `2` | Insere 2 Coca-Cola 3L na **posição 0** |
| 7 | `7` | Carrinho com as posições 0, 1 e 2 |
| 8 | `8`, `5000` | Pagamento recusado: falta o atendente liberar o +18 |
| 9 | `6`, `2` | Remove o item da **posição 2** (a Heineken) |
| 10 | `8`, `5000` | Paga R$ 36,47 com R$ 50: push na pilha e troco guloso |
| 11 | `9`, depois `2` | Topo da pilha (última venda) e João esperando na fila |
| 12 | `0` | Sai liberando toda a memória |

### Desafio extra — interface em outra linguagem

A mesma lógica em C também roda como API HTTP, e a interface do totem e do gerente é feita em **React + TypeScript** e conversa com o C pela rede (veja "Como rodar" abaixo).

![Totem com itens no cupom](docs/imagens/f1-totem-caixa-desktop-1366.png)

## Sumário da documentação

| Documento | O que explica |
|---|---|
| [docs/estruturas-de-dados.md](docs/estruturas-de-dados.md) | Cada estrutura de dados, onde está no código, por que foi usada e o custo das operações, com diagramas (incluindo fila de clientes, carrinho por posição e mapa de ponteiros na seção 13) |
| [docs/fluxogramas.md](docs/fluxogramas.md) | Arquitetura MVC, requisição, totem, finalização da compra, estoque, ciclo de memória, pagamento com estados, +18 e atendente, inventário, gravação em disco, fila de clientes, carrinho por posição, demo no terminal e caminhos dos ponteiros |
| [docs/contrato-api.md](docs/contrato-api.md) | Rotas da primeira versão, formatos de entrada e saída e códigos de erro |
| [docs/contrato-api-v2-caixa.md](docs/contrato-api-v2-caixa.md) | Rotas novas do caixa: pagamento com estados e atendente/+18 |
| [docs/contrato-api-v3-estoque.md](docs/contrato-api-v3-estoque.md) | Rotas novas do estoque: saída com motivo e inventário |
| [docs/persistencia-c2.md](docs/persistencia-c2.md) | Como vendas e movimentações são gravadas em disco e o aviso de falha |
| [docs/dados-demo.md](docs/dados-demo.md) | Base de demonstração com 65 produtos reais (EAN do Open Food Facts) |
| [docs/acessibilidade.md](docs/acessibilidade.md) | O que foi feito e testado de acessibilidade |
| [docs/execucao-api.md](docs/execucao-api.md) | Como compilar, rodar e testar a API; limites do servidor |
| [docs/direcao-visual.md](docs/direcao-visual.md) | Identidade visual (cores, fontes, tom dos textos, animações) |
| [docs/telas.md](docs/telas.md) | Galeria com todas as telas |
| [web/README.md](web/README.md) | Detalhes do front-end |

## Como rodar

Requisitos: um compilador C (`cc`/`gcc`/`clang`) com `make`, e Node.js 22 ou mais novo.

```sh
# 1) API em C — terminal 1
make -C api run              # compila e sobe em http://127.0.0.1:8080

# 2) Front-end — terminal 2
cd web
npm install
npm run dev                  # abre em http://localhost:5173
```

- **Totem:** `http://localhost:5173/`
- **Gerente (estoque):** `http://localhost:5173/gerente` (ou o botão "Gerente" no canto do totem)

Pare a API com `Ctrl+C`: ela salva o estoque em `api/data/produtos.csv` e libera toda a memória antes de sair. As vendas ficam em `api/data/produtos.csv.vendas.csv` e as movimentações em `api/data/produtos.csv.movimentos.csv`.

**Demonstração com produtos reais** (Coca-Cola, Nescau, Heineken etc.):

```sh
make -C api all
cp api/data/produtos-demo.csv /tmp/produtos-demo.csv
./api/build/caixa-api 8080 /tmp/produtos-demo.csv
```

Códigos para testar estão em [docs/dados-demo.md](docs/dados-demo.md) (ex.: Coca-Cola 2L `7894900011517`, Heineken 350ml `7896045523412`, que é +18).

> Dica: para não alterar o arquivo de exemplo do repositório, rode com uma cópia:
> `cp api/data/produtos.csv /tmp/produtos.csv && ./api/build/caixa-api 8080 /tmp/produtos.csv`

## Testes

```sh
make -C api cli         # demonstração no terminal (Modalidade 1)
make -C api test        # testes das estruturas, da persistência, do texto e do HTTP
make -C api sanitize    # os mesmos testes com AddressSanitizer e UndefinedBehaviorSanitizer
make -C api test-api    # sobe a API de verdade e chama todas as rotas com curl

cd web
npm run test            # Vitest + Testing Library
npm run lint && npm run typecheck && npm run build
```

## Organização (MVC dos dois lados)

```text
api/
├── Makefile
├── data/
│   ├── produtos.csv             # estoque de exemplo (13 produtos)
│   └── produtos-demo.csv        # base de demonstração (65 produtos reais)
├── src/
│   ├── main.c                   # inicia o Contexto, carrega o CSV, roda o servidor HTTP
│   ├── main_cli.c               # demonstração interativa no terminal (Modalidade 1)
│   ├── model/                   # MODEL: regras e estruturas de dados (não sabe que existe HTTP)
│   │   ├── produto.{h,c}        #   lista encadeada ordenada (estoque) + EAN + custo médio + filtros
│   │   ├── carrinho.{h,c}       #   lista de itens que APONTAM para produtos + inserir/remover por posição
│   │   ├── fila_clientes.{h,c}  #   fila FIFO dinâmica de clientes (inicio e fim em O(1))
│   │   ├── venda.{h,c}          #   venda com vetor dinâmico + pilha de vendas + troco guloso
│   │   ├── movimentacao.{h,c}   #   fila circular das últimas 50 movimentações
│   │   ├── caixa.{h,c}          #   finalizar compra (sem baixa parcial)
│   │   ├── pagamento.{h,c}      #   máquina de estados de cartão e Pix (simulação)
│   │   ├── inventario.{h,c}     #   vetor de ponteiros: valida tudo, depois aplica
│   │   ├── historico.{h,c}      #   append de vendas/movimentos + vetor de pendências
│   │   ├── persistencia.{h,c}   #   ler e gravar o CSV de estoque
│   │   └── resultado.{h,c}      #   códigos de retorno (C não tem exceções)
│   ├── view/                    # VIEW: transforma dados em JSON
│   │   ├── texto.{h,c}          #   texto que cresce com realloc
│   │   └── view_json.{h,c}
│   ├── controller/              # CONTROLLER: requisição -> model -> view
│   │   ├── contexto.{h,c}       #   estado da aplicação passado por ponteiro
│   │   ├── controller_caixa.{h,c}
│   │   ├── controller_estoque.{h,c}
│   │   ├── controller_pagamento.{h,c}
│   │   ├── controller_atendente.{h,c}
│   │   └── controller_inventario.{h,c}
│   └── http/                    # transporte (fora do MVC)
│       ├── servidor.{h,c}       #   sockets POSIX
│       ├── roteador.{h,c}       #   tabela de rotas com ponteiro para função
│       └── formulario.{h,c}     #   lê campos x-www-form-urlencoded
└── tests/

web/src/
├── models/        # MODEL: tipos do contrato e funções puras (formatar dinheiro, validar)
├── services/      # único lugar que faz fetch para a API
├── controllers/   # CONTROLLER: hooks useCaixa e useEstoque (estado + ações)
└── views/         # VIEW: páginas e componentes, só apresentação
```

Mais detalhes e diagramas em [docs/fluxogramas.md](docs/fluxogramas.md).

## Funcionalidades

### Caixa de autoatendimento (totem)
- Tela inicial "Bora passar as compras?".
- Passar produto pelo código (campo grande + teclado numérico na tela) ou pela busca por nome com sugestões.
- **Conferência do código de barras:** códigos EAN-8 e EAN-13 têm o dígito verificador conferido ("Código inválido" se não bater); outros códigos internos aceitam de 1 a 31 letras e números.
- Cupom com os itens, quantidade (+ / −), remover item, total e botão Pagar sempre visíveis.
- Impede passar mais unidades do que há em estoque ("Esgotado na prateleira") e avisa código inexistente.
- Cancelar a compra.
- **Pagamento em dinheiro** com valor recebido, troco e troco separado em cédulas e moedas (algoritmo guloso).
- **Pagamento simulado com estados (cartão e Pix):** pendente → aprovado ou recusado; dá para tentar de novo, trocar a forma ou desistir. Com pagamento pendente o cupom fica travado. Não há banco nem Pix real.
- **Chamar atendente** (ajuda ou conferência de idade).
- **Produtos +18** (ex.: cervejas): bloqueiam o pagamento até o atendente liberar. Item +18 passado depois da liberação volta a bloquear.
- **Acessibilidade básica:** navegação por teclado com foco visível, avisos lidos por leitor de tela (`aria-live`), botões com nome, contraste conferido com axe-core e respeito a "reduzir movimento".
- Recibo da compra e volta ao início.

### Estoque (gerente)
- Resumo: total de produtos, produtos com estoque baixo, valor em estoque a preço de venda e **a preço de custo**, produtos sem custo, número de vendas e faturamento, com gráfico.
- Lista de produtos com busca por nome ou código, filtro "só estoque baixo", **custo médio e margem** de cada produto.
- Cadastrar, editar (nome, preço, custo, estoque mínimo, **marcar como +18**) e remover produto (bloqueado se estiver num carrinho aberto).
- **Entrada com custo:** o custo médio é recalculado pela média ponderada (o que tinha × custo antigo + o que entrou × custo novo).
- **Saída com motivo obrigatório:** avaria, vencimento, uso interno ou outro, com observação opcional.
- **Inventário:** contar vários produtos de uma vez; a API confere tudo antes e só depois ajusta (nada muda se um item estiver errado). Mostra saldo anterior, contagem e diferença, com motivo (erro de contagem, perda não registrada, avaria, outro).
- Histórico das últimas 50 movimentações (entradas, saídas, vendas, inventário, cancelamentos, atendente) com motivo e saldos, e das últimas vendas.
- **Tudo salvo em disco:** estoque em CSV; vendas e movimentações em arquivos que só recebem linhas no fim (append). Se a gravação falhar, a operação vale, aparece um aviso e a API tenta de novo depois.
- **Base de demonstração** com 65 produtos reais (EAN conferidos no Open Food Facts), incluindo 5 cervejas +18.

## Limites conhecidos (de propósito, para manter simples)
- Um carrinho só (um totem) e servidor de uma thread.
- A gravação em três arquivos não é uma transação: numa queda no meio, um arquivo pode ficar atualizado e outro não (detalhes em [docs/persistencia-c2.md](docs/persistencia-c2.md)).
- Pagamento com cartão/Pix e liberação do atendente são **simulação**: não há banco, Pix real, login nem conferência de documento.
- O estado do pagamento não é salvo; se a API reiniciar com um pagamento pendente, ele some (a venda não aconteceu).
- A API escuta só em `127.0.0.1` e não tem login.
