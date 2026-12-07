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

## Fatias
| # | Fatia | Dono | Depende de | Branch | Status |
|---|---|---|---|---|---|
| 0 | Contrato: headers do model + contrato da API | CTO | — | main | feito |
| B1 | Models em C + testes + Makefile | Back-end | 0 | feature/api-modelos | a fazer |
| J1 | Buffer de texto dinâmico + escape JSON + testes + CSV de exemplo | Junim | 0 | feature/api-texto | a fazer |
| V0 | Briefing visual (uma mensagem) | CMO | — | — | a fazer |
| B2 | HTTP, roteador, controllers, view JSON, main | Back-end | B1, J1 | feature/api-http | a fazer |
| J2 | Persistência CSV + testes | Junim | B1 | feature/api-persistencia | a fazer |
| F1 | Front: base + MVC + tela do caixa | Front-end | V0 | feature/web-caixa | a fazer |
| F2 | Front: telas do estoque | Front-end | F1 | feature/web-estoque | a fazer |
| D1 | Documentação com fluxogramas e capturas | CTO consolida (Back-end: API; Front-end: capturas) | B2, F2 | feature/docs | a fazer |

Revisões: Back-end → QA → CTO. Front-end → CMO e QA em paralelo → CTO.
