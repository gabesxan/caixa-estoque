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
