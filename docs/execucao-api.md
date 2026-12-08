# API em C — execução e fluxo MVC

Na raiz do repositório:

```sh
make -C api all
make -C api run
```

O servidor escuta **somente 127.0.0.1**. Para configurar porta e arquivo, execute dentro de `api/`:

```sh
./build/caixa-api 8081 data/produtos.csv data/vendas.csv
# Ou use o ambiente; um argumento explícito tem prioridade sobre PORTA.
PORTA=8081 ./build/caixa-api
```

Sem configuração: porta `8080`, arquivo `data/produtos.csv` relativo à pasta atual. Um CSV ausente gera aviso e estoque vazio. Interrompa com `Ctrl+C` (SIGINT); SIGTERM também salva e libera os modelos. Nenhum processamento de arquivo ou liberação ocorre dentro do handler de sinal.

## Organização

1. `http/servidor`: recebe cabeçalhos e corpo completos, confere limites e monta `Requisicao`. Envia JSON com comprimento em bytes, CORS e fechamento da conexão.
2. `http/roteador`: percorre uma tabela `{metodo, padrao, Acao}`. `Acao` é um ponteiro para função: a linha selecionada determina qual controller executar. `:codigo` é copiado e decodificado em buffer limitado.
3. `controller`: converte campos de formulário e chama as regras do model. Recebe `Contexto *`, sem estado global. Ao remover produto, verifica se o carrinho ainda aponta para ele.
4. `model`: conserva as regras e estruturas de dados de B1/J2.
5. `view/view_json`: escreve objetos com o buffer dinâmico de J1, escapando strings com `texto_anexar_json_string`.

## Limites explícitos

- Uma thread e um carrinho global por processo, adequado a um totem.
- Cabeçalhos: até 8192 bytes, incluindo linha inicial e separadores; corpo: até 8192 bytes; caminho: até 1023 bytes. Excesso retorna 413 com código `INVALIDO`.
- HTTP/1.0 e HTTP/1.1 com `Content-Length`; comprimentos repetidos/inválidos, transfer-encoding, Expect e enquadramento malformado retornam 400. Não há chunked, keep-alive ou pipelining.
- Corpo não vazio exige `Content-Type: application/x-www-form-urlencoded`. `%XX` e `+` são decodificados; escapes incompletos, NUL decodificado, campo solicitado duplicado e números inválidos retornam 400.
- Socket aceito usa timeout de leitura e escrita de 3 segundos. Pedido incompleto que expira retorna 400. SIGINT/SIGTERM interrompem também uma leitura incompleta.
- Memória é a fonte da verdade. Se salvar CSV falhar, a operação retorna sucesso e escreve aviso em stderr; outra alteração ou o encerramento tenta novamente. Decisão aprovada pelo CTO, registrada no contrato.
- `/api/vendas` mostra até 20 vendas recentes; `total` informa o número completo de vendas recuperadas e novas. Movimentos mostram até 50 entradas, mais recentes primeiro.

## Validação reproduzível

```sh
make -C api all test
UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize
make -C api test-api
make -C api test-supervisao
# Exercita o servidor real também sob ASan/UBSan:
cd api
API_BINARIO=build/sanitize/caixa-api UBSAN_OPTIONS=halt_on_error=1 bash tests/test_api.sh
# No macOS, verifica vazamentos no servidor ao receber SIGINT:
VERIFICAR_LEAKS=1 bash tests/test_api.sh
```

Os testes ponta a ponta copiam o CSV para uma pasta temporária, usam porta alta, encerram seus processos e removem seus arquivos. O CSV versionado não é modificado. O teste apaga a cópia do arquivo antes de enviar SIGINT para comprovar que o encerramento a recupera da memória.

`test_api.sh` roda com stdin fechado e teto global de **60 segundos**, inclusive a limpeza. `TEMPO_LIMITE_TESTE_API` permite escolher de 1 a 300 segundos. Ao expirar, o supervisor devolve 124 e encerra o grupo de processos exclusivo daquela rodada; SIGINT/SIGTERM também passam pela limpeza. Todos os curls têm `--max-time`. `test-supervisao` provoca um curl travado, confere o timeout e testa SIGTERM, sem deixar servidor vivo.

A C2 acrescenta recuperação de vendas/eventos, arquivo de vendas opcional em `argv[3]` e aviso de falha de disco. Veja [persistencia-c2.md](persistencia-c2.md) para formato, caminhos e limites de consistência entre arquivos.
