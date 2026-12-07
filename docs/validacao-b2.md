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

Sem teste em Linux ou outro sistema operacional; sem integração com o Front-end nesta fatia. Servidor local de uma thread, sem keep-alive/chunked. O timeout é por operação de socket. Falhas de disco preservam sucesso em memória conforme decisão do CTO. Consulte [[execucao-api.md]] para limites e comandos.

Revisão independente do QA: pendente. Sem push ou merge. Os testes encerram todos os servidores que iniciam; binários e relatórios temporários ficam em `api/build/`, ignorados pelo Git.
