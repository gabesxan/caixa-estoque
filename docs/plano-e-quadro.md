# Plano e quadro de status — Caixa de autoatendimento + Estoque

Pedido do Gabriel (2026-12-07): caixa de autoatendimento e estoque simples, API em C (MVC, ponteiros, estruturas de dados, código comentado em português e fácil de explicar a um estudante de Estrutura de Dados) e front na stack padrão da equipe. Documentação completa com fluxogramas e imagens. **Sem push** e **sem trailer "Co-authored-by: OpenBot"** nos commits.

## Decisões técnicas (CTO)
| Decisão | Motivo | Alternativa descartada |
|---|---|---|
| Um repositório, uma API com dois controllers (caixa e estoque) que compartilham a mesma lista de produtos | O caixa precisa dar baixa no estoque; é mais fácil de explicar um só modelo | Duas APIs separadas conversando por HTTP (complexo demais para o objetivo) |
| HTTP com sockets POSIX, sem bibliotecas externas | Compila com `make` em qualquer Mac/Linux, e o aluno vê tudo | libmicrohttpd/mongoose (esconde o que importa) |
| Corpo `x-www-form-urlencoded`, resposta JSON | Ler formulário em C é simples; gerar JSON é só escrever texto | Parser de JSON em C |
| Dinheiro em centavos (`int`) | Evita erro de arredondamento de `float` | `double` |
| Estruturas: lista encadeada ordenada (estoque), lista com ponteiro para nós de outra lista (carrinho), pilha (vendas), fila circular (movimentações), vetor dinâmico (itens da venda e buffer de texto), ponteiro para função (rotas e filtros), algoritmo guloso (troco) | Cobre o conteúdo da disciplina num projeto pequeno | — |
| Persistência só do estoque em CSV | Mantém pequeno; vendas ficam na memória | SQLite |
| Front: React 18 + TypeScript + Vite + Radix Themes + Material Symbols + Motion + React Router + Recharts + Vitest, organizado em MVC (models, services, controllers = hooks, views) | Stack padrão da equipe | — |

Riscos: servidor de uma thread só (atende uma requisição por vez — suficiente para um totem); um carrinho global (um totem).

## Fatias (estado final)
| # | Fatia | Dono | Revisão | Status |
|---|---|---|---|---|
| 0 | Contrato: headers do model + contrato da API | CTO | — | feito |
| V0 | Direção visual | CMO | CTO | feito |
| B1 | Models em C + testes + Makefile | Back-end | QA → CTO | feito |
| J1 | Texto dinâmico + escape JSON + CSV de exemplo | Junim | QA → CTO | feito |
| J2 | Persistência CSV + testes | Junim | QA → CTO | feito |
| B2 | HTTP, roteador, controllers, view JSON, main, teste ponta a ponta | Back-end | QA → CTO | feito |
| F1 | Front: base MVC + totem | Front-end | CMO + QA → CTO | feito |
| F2 | Front: área do gerente | Front-end | CMO + QA → CTO | feito |
| F3 | Teste ao vivo com a API em C + capturas reais | Front-end | CMO + QA → CTO | feito |
| D1 | README, estruturas de dados, fluxogramas, galeria | CTO | — | feito |
| D2 | Diagramas em PNG | Front-end | CTO | feito |
| J3 | Comentários didáticos nas camadas HTTP/controller/view | Junim | QA → CTO | feito |

Tudo integrado na branch `feature/integracao`. Sem remoto e sem push.

## Decisões tomadas durante o projeto
- Totais acima de `INT_MAX` são recusados com `INVALIDO` (estouro de `int` com sinal é comportamento indefinido em C).
- Falha ao gravar o CSV não desfaz a operação: a memória é a fonte da verdade; aviso em stderr e nova tentativa na próxima gravação e no encerramento.
- Porta: argumento > variável `PORTA` > 8080. Arquivo: argumento > `data/produtos.csv`. Limites de 8 KiB e timeout de 3 s por conexão.

## Versão 2 — pesquisa do Crivo (2026-12-07)

Gabriel pediu o que faltava para um caixa bom (pesquisa do Crivo) e uma base com EAN de produtos reais. Escolhas dele: **os 5 itens do Crivo** no caixa e **inventário + motivos + custo** no estoque.

| # | Fatia | Dono | Revisão | Status |
|---|---|---|---|---|
| J4 | Base de demonstração com 60 EAN reais (Open Food Facts) | Junim | QA → CTO | feito |
| C1 | Dígito verificador EAN-8/EAN-13 | Back-end | QA → CTO | feito |
| C2 | Vendas e movimentações salvas em disco + aviso de gravação | Back-end | QA → CTO | feito |
| C3 | Atendente e produto +18 (API) | Back-end | QA → CTO | feito |
| C4 | Pagamento simulado com estados (API) | Back-end | QA → CTO | feito |
| C5 | Acessibilidade básica | Front-end | CMO + QA → CTO | feito |
| C34-web | Telas de atendente, +18 e pagamento com estados | Front-end | CMO + QA → CTO | feito |
| E3 | Custo médio ponderado e margem (API) | Back-end | QA → CTO | feito |
| W2/W3 | Telas de custo, margem e aviso de gravação | Front-end | CMO + QA → CTO | feito |
| E12-api | Saída com motivo e inventário (API) | Back-end | QA → CTO | feito |
| E12-web | Telas de saída com motivo e inventário | Front-end | CMO + QA → CTO | feito |
| J5 | 5 cervejas +18 na base de demonstração | Junim | CTO | feito |
| D3 | Documentação v2 (README, fluxogramas 7–10, estruturas 9–12, telas) e diagramas PNG | CTO | — | feito |

Tudo integrado na branch `feature/v2-final`. Sem remoto e sem push.

### Decisões da versão 2
| Decisão | Motivo | Alternativa descartada |
|---|---|---|
| Pagamento de cartão/Pix como máquina de estados simulada | Mostra estados e transições sem depender de banco real | Integração com maquininha ou Pix real |
| Regra do +18 no model, não na tela | Vale para todas as formas de pagamento e não dá para contornar pelo front | Bloqueio só no React |
| Inventário em dois passos (validar tudo, depois aplicar) | Nunca deixa meio inventário aplicado | Aplicar item a item e desfazer em erro |
| Vendas e movimentos em arquivos append; falha de gravação não desfaz a operação | A memória é a fonte da verdade; o caixa não trava por disco | Banco de dados (SQLite) ou transação entre arquivos |
| Valor do estoque continua a preço de venda; custo vem em campo separado | Não quebra quem já usava o resumo | Trocar o significado do campo |

Riscos aceitos: gravação em três arquivos não é atômica; estado do pagamento some num reinício; atendente sem login (simulação).
