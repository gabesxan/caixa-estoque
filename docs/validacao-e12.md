# E12 — inventário (E1) e motivo obrigatório na saída (E2)

Base: `feature/e12-api` a partir de `cfe5e7a` (web-v3 + C3 + contrato v3). Contrato seguido: [contrato-api-v3-estoque.md](contrato-api-v3-estoque.md). Revisão independente do QA: pendente.

## Implementação

- `model/movimentacao`: `MotivoMovimento` (tabela de textos na ordem do enum), `observacao[101]`, `saldo_anterior`/`saldo_novo`, tipo `MOV_INVENTARIO` e `movimento_criar` (zera todos os campos). Funções `motivo_vale_para_saida` e `motivo_vale_para_inventario` são passadas como **ponteiro para função** em `campo_motivo` (contexto.c).
- `model/inventario`: vetor `ItemInventario` com `malloc`; `inventario_preparar` valida tudo (formato, 1–100 itens, 0–`QUANTIDADE_MAXIMA`, repetido por endereço, inexistente) e só então entrega o vetor; `inventario_aplicar` não falha. Diagrama no cabeçalho.
- `controller_inventario.c`: trava de pagamento pendente → campos → preparar → reservar eventos → aplicar → um movimento `inventario` por item com diferença ≠ 0 → salvar.
- Saída exige motivo e aceita observação; o chamado de atendente grava `motivo` ajuda/idade.
- Log em disco com 11 campos, lendo também o formato antigo de 7.
- Web: só tipo `inventario` (rótulo "Ajuste de inventário", ícone `inventory_2`) e campos opcionais em `Movimento`.

## Resultados reais — macOS ARM64, 2026-12-07

- `make -C api clean all test`: sem warnings; inventário **211 verificações**, demais suítes OK.
- `UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize`: passou; servidor sanitizado passou na suíte de API.
- `set -o pipefail; make -C api test-api </dev/null`: **164 chamadas curl**, mais `test_inventario_api.py` (reinício com motivo/observação/saldos e linha antiga) e as suítes anteriores.
- `VERIFICAR_LEAKS=1 bash tests/test_api.sh`: 0 leaks no servidor encerrado por SIGINT; `leaks --atExit` em `test_inventario` e `test_historico`: 0.
- `clang --analyze -analyzer-werror` nos .c alterados: sem diagnóstico.
- Web: `npm ci`, `npm test` **26/26**, `typecheck`, `lint` e `prettier --check` passaram.

Não testado: telas no navegador contra a API real e Linux. `darSaida` do web ainda não envia `motivo` (Front-end).
