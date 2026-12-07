# B2 — resultado de validação

Data: 2026-12-07. Ambiente verificado: macOS ARM64, compilador Apple Clang, C11 com os flags do Makefile e `-Werror`.

## Resultados reais

- `make -C api all`: binário `api/build/caixa-api` compilado sem warnings.
- `make -C api test`: formulário (26 verificações), parser/roteador/views/controllers, modelos (368), falhas de alocação (20), persistência (67) e texto passaram. Avisos de CSV inválido/falha de gravação são provocados pelos testes.
- `UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize`: todos os executáveis de teste passaram, sem diagnósticos de ASan/UBSan; o servidor sanitizado também foi compilado.
- `make -C api test-api`: **54 chamadas curl** passaram, cobrindo todas as rotas e erros principais do contrato, CORS, comprimento do corpo e JSON interpretado de verdade.
- `API_BINARIO=build/sanitize/caixa-api UBSAN_OPTIONS=halt_on_error=1 bash tests/test_api.sh`, em `api/`: as mesmas chamadas e testes de transporte passaram sob ASan/UBSan.
- `VERIFICAR_LEAKS=1 bash tests/test_api.sh`, em `api/`: as mesmas chamadas passaram; servidor encerrado por SIGINT com conexão incompleta aberta; **0 leaks for 0 total leaked bytes**.
- Transporte real: fragmentação de cabeçalhos e corpo, limites 413, headers/comprimentos inválidos, chunked recusado, tipo de corpo incorreto e timeout de pedido incompleto passaram.
- Arranque: prioridade de argv sobre PORTA, porta por ambiente, argumentos inválidos, CSV ausente e encerramento por SIGTERM passaram. O CSV removido do disco durante a sessão foi recuperado da memória no SIGINT.

## Escopo e limitações

Sem teste em Linux ou outro sistema operacional; sem integração com o Front-end nesta fatia. Servidor local de uma thread, sem keep-alive/chunked. O timeout é por operação de socket. Falhas de disco preservam sucesso em memória conforme decisão do CTO. Consulte [execucao-api.md](execucao-api.md) para limites e comandos.

**Revisão independente do QA: APROVADA no commit `ff47f9f`, em 2026-12-07.** O QA repetiu `all test`, `test-supervisao`, `test-api` com stdin fechado e `pipefail`, `sanitize` e a rodada completa com `VERIFICAR_LEAKS=1`, todos com saída 0 e zero vazamentos. Confirmou Git limpo e nenhum servidor restante. Front-end e Linux permanecem sem validação nesta fatia.

Sem push ou merge. Os testes encerram todos os servidores que iniciam; binários e relatórios temporários ficam em `api/build/`, ignorados pelo Git.

## Correção após achado da revisão do CTO

O CTO encontrou uma rodada de `test-api` pendente com stdin fechado e stdout ligado a `tail`. O problema estava no script de teste: a API podia responder ao primeiro curl antes de o pai ler o arquivo de PID; `servidor` permanecia vazio, a checagem falhava e a trap executava `wait` sem antes sinalizar o servidor. O cenário foi reproduzido com rastreamento: `test -n ''` → `limpar` → `wait` sobre servidor vivo. Não era falha do transporte HTTP.

Correção: lançamento direto da API e captura imediata de `$!`, sem arquivo de PID no modo normal. O modo leaks continua descobrindo o filho direto do leaks e repete a leitura depois da prontidão se necessário. Um supervisor Python aplica teto global de 60s, fecha stdin e possui um grupo exclusivo para a árvore do teste. Timeout devolve 124; SIGINT/SIGTERM encerram a árvore. No macOS, processos já encerrados são recolhidos e zombies não recebem novos sinais; recusas de sinal a processos vivos continuam sendo erros. Esse comportamento de zombies no macOS é documentado no [registro de diagnóstico da Mozilla](https://bugzilla.mozilla.org/show_bug.cgi?id=1329528).

Regressão: `make -C api test-supervisao` simula um curl que ignora o limite próprio, exige saída 124 pelo teto global e confere que o grupo não tem processos executando; também verifica SIGTERM do supervisor. O comando da revisão é repetido com `pipefail` para preservar falhas do make:

```sh
set -o pipefail
make -C api test-api </dev/null 2>&1 | tail -4
```

Resultado após correção: regressão de supervisão passou; comando acima saiu 0 com as 54 chamadas, transporte e arranque aprovados. A rodada com `VERIFICAR_LEAKS=1` também passou e informou 0 vazamentos. Nenhum servidor permaneceu em execução. A correção modifica apenas testes/Makefile/documentação, sem alterar o C de produção.
