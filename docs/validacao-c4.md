# C4 — pagamento simulado com estados

Base: `feature/c4-pagamento` a partir de `c4312d8`, com C1/C2/E3/J4 e web C3/C4 integrado pelo CTO. Contrato seguido: [contrato-api-v2-caixa.md](contrato-api-v2-caixa.md), seção C4. **QA: APROVADA no commit `2507c2e`.**

O QA repetiu build/testes, sanitizers, `leaks` nos testes de pagamento/memória, suíte API (96 chamadas) e web (24/24, typecheck e lint), todos com saída 0. Também conferiu a máquina via API ao vivo: trava enquanto pendente, edição após recusa, desistência, aprovação com demonstração e erro sem pendente. Confirmou servidor encerrado e Git limpo. Integração visual no navegador e Linux não foram testados.

## Implementação

`model/pagamento.h` contém enum, struct e diagrama textual da máquina. As transições não alocam recursos externos: NENHUM/RECUSADO → PENDENTE; PENDENTE → RECUSADO; aprovação bem-sucedida ou desistência → NENHUM. Somente PENDENTE trava o carrinho. Solicitação de cartão/Pix confere carrinho/limites e não cria venda nem baixa estoque; aprovação chama `caixa_finalizar`, reconferindo as regras. Falha na finalização deixa RECUSADO e devolve o erro original.

Tentativas sobem a cada solicitação válida, inclusive depois de uma recusa; pedidos repetidos enquanto PENDENTE devolvem 409 e não incrementam. Aprovação, desistência e pagamento em dinheiro concluído zeram a máquina. Estado e tentativas são transitórios, não recuperados no reinício; vendas aprovadas continuam persistidas pela C2. Recusas e desistências registram eventos com código/nome vazios e quantidade 0, sem baixa de estoque. A fila e o log entendem os dois novos tipos.

Dinheiro continua finalizando imediatamente. Cartão/Pix devolvem 202; consultar, simular e desistir usam as rotas do contrato. Simular sem PENDENTE devolve 409 SEM_PAGAMENTO_PENDENTE. DELETE é idempotente e conserva itens. O exemplo `00020126...BIPDEMO` é fixo, propositalmente inválido e só aparece no Pix. Todas as vendas serializadas recebem `demonstracao=true`; não há banco, maquininha, QR ou cobrança real.

O web recebeu somente tipos/rótulos de eventos e os dois casos do mapa de ícones do gerente, **autorizados pelo CTO** após o typecheck identificar switch exaustivo. Recusado usa ícone `error`; desistido usa `close`; ambos usam categoria neutra. Sem mudanças em JSX, layout, hooks ou telas do fluxo C3/C4. A branch web-v2 não foi mesclada.

## Resultados reais — macOS ARM64, 2026-12-07

- `make -C api all test`: passou, sem warnings de compilação; máquina de pagamento com **33 verificações**.
- Falhas de alocação: **28 verificações** passaram, incluindo aprovação que falha na alocação da venda ou do vetor e deixa RECUSADO sem baixa/venda parcial.
- Suítes C1/C2/E3 anteriores passaram: modelos 368, EAN 18, custo 35, persistência 92, formulário 26, histórico, HTTP e texto.
- `UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize`: passou sem diagnóstico de ASan/UBSan.
- `set -o pipefail; make -C api test-api </dev/null 2>&1 | tail -6`: passou com **96 chamadas curl**, transporte, arranque, supervisão e recuperação/permissão da C2.
- `API_BINARIO=build/sanitize/caixa-api UBSAN_OPTIONS=halt_on_error=1 bash tests/test_api.sh`, em `api/`: as mesmas 96 chamadas passaram no servidor sanitizado.
- `VERIFICAR_LEAKS=1 bash tests/test_api.sh`, em `api/`: passou, servidor encerrado por SIGINT com **0 leaks for 0 total leaked bytes**.
- `leaks --atExit` em `build/test_pagamento` e `build/test_memoria`: zero vazamentos em ambos. O macOS restringe exibição de conteúdo da memória de processo não depurável; ainda produziu os relatórios com saída 0.
- Análise estática dos modelos/controllers/view/roteador alterados com `clang --analyze -Xanalyzer -analyzer-werror`: sem diagnóstico. Relatórios em `api/build/analise-c4/`.
- Web: `npm test` **24/24**; `npm run typecheck` e `npm run lint` passaram. Avisos conhecidos de Motion/Router/Recharts em jsdom permanecem, sem falhas.

## Casos cobertos

Pix pendente → aprovação → venda; cartão recusado → nova tentativa → aprovação; GET pendente/recusado/null; Pix apenas no Pix; carrinho travado nas quatro operações e novo pagamento bloqueado; resultado inválido preserva espera; aprovação duplicada sem segunda venda; desistir com itens preservados; aprovação sem estoque vira recusada e não cria venda; eventos recuperados do log; todas as vendas marcadas como demonstração. O diagrama e os testes unitários incluem transições inválidas, contador e limites.

Não foi validado o Front-end contra API real no navegador nesta fatia; seus testes usam fetch simulado. Linux não testado. C3 não foi implementada. Sem push, merge ou trailer Co-authored-by. Servidores de testes encerrados; artefatos em `api/build/`, ignorados pelo Git.
