# C2 — evidências de validação

Ambiente: macOS ARM64, 2026-12-07. Branch `feature/c2-vendas`, baseada em `feature/integracao` com J3. **QA: APROVADA no commit `e95dca2`.**

O QA repetiu build/testes, sanitizers, `leaks` nos dois testes de histórico, suíte de API e web (18/18, lint e typecheck), todos com saída 0; confirmou Git limpo e nenhum servidor restante. A falha de permissão e a recuperação foram verificadas pela suíte automatizada, sem repetição manual fora dela. Linux não foi testado.

## Resultado real

- `make -C api all test`: passou, C11 com os flags existentes e `-Werror`, sem warnings do compilador. Novos testes de histórico e de recuperação de 65 eventos passaram, além das suítes existentes.
- `UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize`: passou sem diagnóstico de ASan/UBSan.
- `set -o pipefail; make -C api test-api </dev/null 2>&1 | tail -5`: passou; 54 chamadas existentes, transporte, arranque e a nova suíte de reinício/permissão/recuperação.
- `API_BINARIO=build/sanitize/caixa-api UBSAN_OPTIONS=halt_on_error=1 bash tests/test_api.sh`, em `api/`: passou com o servidor sanitizado.
- `VERIFICAR_LEAKS=1 bash tests/test_api.sh`, em `api/`: passou, servidor encerrado por SIGINT, **0 leaks for 0 total leaked bytes**.
- `leaks --atExit -- ./build/test_historico` e `leaks --atExit -- ./build/test_contexto_historico`: **0 vazamentos** em ambos. O macOS avisa sobre a limitação de exibição de memória de processo não depurável; o relatório de vazamentos foi emitido com saída 0.
- Análise estática dos arquivos alterados com `clang --analyze -Xanalyzer -analyzer-werror`: passou após impedir releitura de stream em EOF/erro. Relatórios em `api/build/analise-c2/`.
- Web: `npm test` passou com **18 testes**; `npm run lint` e `npm run typecheck` passaram. Há avisos das dependências nos testes de views (Motion, flags futuras do Router e dimensões do Recharts em jsdom); nenhum teste falhou.

## Casos demonstrados

Vendas voltam após reinício com os mesmos itens, valores, troco, ordem e próximo id. Cancelamento e remoção de item voltam na fila. Linha inválida, cauda sem newline e bloco sem F são ignorados. Append repetido não duplica venda recuperada. Arquivo ausente começa vazio. Falha de disco mantém 65 eventos pendentes apesar da visão de 50; a gravação posterior recupera todos.

O teste HTTP executa pagamento, reinicia, torna a pasta e os arquivos temporários somente leitura, paga novamente e recebe sucesso com `aviso` e `gravacao_ok=false`. Depois restaura permissões, provoca nova gravação, confere indicador true e reinicia: duas vendas únicas, estoque e eventos recuperados. A fixture nova usa EAN válido para não depender de SKU novo após integrar C1.

## Escopo e pendências

Sem push, merge ou trailer Co-authored-by. Sem alteração de produto.c, resultado.h/.c, view_erro ou produtos.csv, reservados à C1. Arquivos de histórico de uso ficam ignorados pelo Git; testes usam somente temporários próprios. Servidores de teste são encerrados.

O web recebeu tipos e rótulos dos eventos. Conforme a opção da fatia, banner/selo e preservação do aviso em `useCaixa`/`useEstoque` ficam para o Front-end/CTO; não houve redesenho nem validação visual desta C2. Linux, uso simultâneo por vários processos e resistência a queda de energia não foram testados. A ausência de atomicidade entre os três arquivos está documentada em [persistencia-c2.md](persistencia-c2.md).
