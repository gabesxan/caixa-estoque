# C2 — vendas, eventos e estado de gravação

## Execução e formato

```sh
cd api
./build/caixa-api 8080 data/produtos.csv
# Opcional: arquivo de vendas explícito no terceiro argumento.
./build/caixa-api 8080 data/produtos.csv data/vendas.csv
```

O padrão deriva nomes do caminho do estoque: `data/produtos.csv.vendas.csv` e `data/produtos.csv.movimentos.csv`. Isso mantém arquivos lado a lado e isola estoques diferentes. Caminhos textualmente iguais ao estoque, ao seu temporário ou ao log são recusados para não sobrescrever outra estrutura.

Vendas usam blocos CSV simples com separador `;`:

```text
V;1;1796670000;dinheiro;500;1000;500;1
I;A1;Cafe;250;2
F;1
```

- `V`: id, segundos Unix, forma, total, recebido, troco e quantidade de itens distintos.
- `I`: código, nome copiado, preço no pagamento e quantidade. Uma linha por item.
- `F`: id da venda concluída. Só o bloco completo, com contagem e soma corretas, entra na pilha.

Movimentos usam uma linha por evento:

```text
M;1;3;1796670000;2;A1;Cafe
```

Campos: marcador M, id sequencial do evento, tipo numérico do enum, segundos Unix, quantidade, código e nome. Os valores antigos do enum foram mantidos; 5 é cancelamento, 6 é item removido. Cancelamento guarda código/nome vazios. O formato conserva nomes que já não existem no estoque e aceita códigos históricos anteriores à regra atual de EAN.

Os textos de produtos não têm `;`, CR ou LF. O leitor usa linhas limitadas a 511 bytes, valida campos/faixas e ignora linha inválida, bloco incompleto ou repetição de id. Uma venda aceita até 100.000 itens distintos na leitura. Um novo bloco/registro começa com quebra de linha para isolar uma cauda parcial de uma tentativa anterior. Arquivos ausentes equivalem a histórico vazio; erro de leitura real interrompe o arranque para não atender com ids parcialmente recuperados.

## Estruturas e ordem

O arquivo de vendas é cronológico. Ao carregar, cada venda validada é empilhada: o topo continua sendo a mais recente, e `proximo_id` recebe o maior id completo + 1. A fila recebe cópias de movimentos com as datas originais e conserva só os últimos 50.

Antes de uma operação, o contexto reserva espaço num vetor de eventos pendentes. Se faltar memória, a operação é recusada antes de modificar os modelos. O vetor é independente da fila: mesmo com disco indisponível e mais de 50 eventos, a fila pode girar sem descartar o que ainda precisa ser gravado. Pagamentos copiam eventos de todos os itens da venda, sem depender da fila já reduzida pelo model.

Cada pagamento tenta append de vendas, gravação do estoque e append de eventos, **nessa ordem**. Vendas primeiro preserva a evidência do pagamento quando só uma parte consegue ser gravada. Cada append verifica `fflush`, `ferror` e `fclose`; somente depois avança seu cursor ou esvazia as pendências. Repetições com ids iguais são ignoradas no carregamento, inclusive se o resultado de um append anterior era incerto.

**Isto não é uma transação atômica entre venda e estoque, nem entre os três arquivos.** Um pode ser gravado e outro não. Uma queda nesse intervalo pode deixar os arquivos divergentes; não há reparo automático de estoque a partir de vendas. `fflush` confirma a entrega ao sistema operacional, sem promessa de resistência a queda de energia (`fsync` não é usado). A aplicação é de um processo por conjunto de arquivos, sem coordenação de escritores concorrentes.

## Aviso e passagem para o Front-end

A operação continua válida em memória em falha de escrita. Respostas de sucesso trazem `aviso` com a frase do contrato e o resumo traz `gravacao_ok=false`. A próxima gravação/encerramento tenta recuperar as pendências, sem desfazer a compra. Após recuperar todos os writes tentados, o indicador volta a true. Um encerramento com disco ainda indisponível não pode garantir conservação das pendências em memória.

Nesta entrega o web contém os tipos `AvisoGravacao`, `ResumoEstoque.gravacao_ok` e os dois novos eventos, com rótulos neutros. Conforme a opção da fatia, **banner e selo ficam para o Front-end**: `useCaixa`/`useEstoque` devem preservar `resposta.aviso`; a view deve exibi-lo discretamente, e o resumo sinalizar `gravacao_ok === false`. Não houve redesenho nem alteração dos hooks nesta C2.

## Validação

```sh
make -C api all test
UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize
set -o pipefail
make -C api test-api </dev/null 2>&1 | tail -5
cd api
VERIFICAR_LEAKS=1 bash tests/test_api.sh
leaks --atExit -- ./build/test_historico
leaks --atExit -- ./build/test_contexto_historico
cd ../web
npm test
npm run lint
npm run typecheck
```

`test_historico` cobre ausentes, ordem LIFO, ids, append repetido, blocos incompletos e linhas inválidas. `test_contexto_historico` conserva e recupera 65 eventos após falha, embora só 50 caibam na visão. A suíte da API também paga/reinicia, recupera eventos, simula pasta/arquivos sem permissão de escrita, confere aviso/indicador e restaura a escrita sem duplicar vendas. O teste de permissão exige usuário sem privilégios de root; usa apenas uma pasta temporária própria e restaura suas permissões na limpeza.
