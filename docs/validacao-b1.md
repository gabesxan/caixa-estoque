# B1 — Modelos em C: entrega e validação

## Escopo entregue

- Seis modelos implementados conforme os headers, sem alterar assinaturas.
- Estoque ordenado com `anterior`/`atual` na inserção e `Produto **` na remoção; validação de campos e busca ASCII no nome e no código.
- Carrinho com endereços emprestados dos produtos; vendas com cópias próprias; pilha LIFO; fila circular de 50 movimentos; troco guloso com 13 valores.
- Finalização em quatro passos: valida carrinho, confere todo o estoque, confere pagamento, aloca cópia antes de baixar/registrar/empilhar/esvaziar.
- Limite `INT_MAX` alinhado com o CTO e registrado no contrato.
- Makefile descobre cada `tests/test_*.c` separadamente e inclui `src/model/*.c` e `src/view/texto.c` quando existir. HTTP e persistência seguem para as próximas fatias.

## Como reproduzir

Na raiz do worktree:

```sh
make -C api clean
make -C api test
UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize
leaks --atExit -- ./api/build/test_modelos
leaks --atExit -- ./api/build/test_memoria
git diff --check
```

## Resultado real — 2026-12-07, macOS ARM64

- Compilação C11 com todos os flags solicitados e `-Werror`, sem warnings.
- `test_modelos`: **368 verificações passaram**.
- `test_memoria`: **20 verificações passaram**, incluindo falha na primeira e segunda alocação da venda, sem baixa parcial e sem consumo de id.
- AddressSanitizer e UndefinedBehaviorSanitizer: os dois executáveis passaram sem diagnóstico.
- `ASAN_OPTIONS=detect_leaks=1` foi tentado; este runtime informa que não suporta a opção. Aplicado o fallback solicitado com `leaks --atExit` nos dois executáveis: **0 leaks for 0 total leaked bytes** em ambos. O `leaks` avisa que o processo não é depurável e limita a exibição de conteúdo de memória; ainda assim produziu o relatório de vazamentos com saída 0.
- `clang --analyze -std=c11 -Wall -Wextra -Wpedantic -Werror -Isrc src/model/*.c`, dentro de `api`: sem diagnósticos. Os arquivos `.plist` gerados pela análise foram removidos.
- `git diff --check`: sem erros.

## Revisão e limites

**QA: APROVADA**, revisão independente de `baf16b2` em 2026-12-07: repetiu compilação limpa, 368 + 20 verificações, sanitizadores, `leaks` nos dois binários e análise estática de cada `.c`, todos com saída 0. O QA também confirmou headers intactos, ausência do trailer e Git limpo. Não houve teste fora deste Mac.

Sem push, remoto ou merge; nenhum servidor ou emulador foi iniciado. HTTP/view/controller e persistência não foram implementados nesta fatia. Os binários de validação ficam em `api/build/`, ignorados pelo Git e removíveis com `make -C api clean`.
