# C3 — atendente e produto +18

Base: `feature/c3-atendente` a partir de `04994a9` (C4 + web-v2 integrados pelo CTO). Contrato seguido: [contrato-api-v2-caixa.md](contrato-api-v2-caixa.md), seção C3. Revisão independente do QA: pendente.

## Implementação

- `Produto.restrito_idade` (0/1) com `produto_definir_restrito_idade`; CSV ganha a 7ª coluna após `custo_centavos`. Arquivos de 5 e 6 colunas carregam com 0; valor fora de 0/1 recusa a linha. A gravação usa sempre 7 colunas.
- `ItemCarrinho.liberado` e `Carrinho.chamado` (`CHAMADO_NENHUM/AJUDA/IDADE`). A liberação é do **item**: no produto ela passaria ao próximo cliente; no carrinho inteiro, um +18 incluído depois não pediria nova conferência. Explicado com diagrama em `model/carrinho.h`.
- A regra fica no model: `caixa_finalizar` (dinheiro e aprovação de cartão/Pix) e `pagamento_solicitar` devolvem `RES_AGUARDANDO_ATENDENTE` (409).
- `controller_atendente.c`: `POST /api/atendente/chamar` e `/liberar`, sem checar trava de pagamento (não mexem nos itens). Cancelar ou concluir a compra esvazia o carrinho e encerra o chamado.
- Eventos `atendente_chamado` (quantidade 0) e `atendente_liberado` (unidades +18 liberadas). O log aceita os tipos novos por `MOV_ULTIMO_TIPO`.
- Cadastro/edição aceitam `restrito_idade=0|1`; edição sem o campo mantém o valor.
- Web: só tipos, rótulos e ícones dos dois eventos (`notifications_active`, `verified_user`).
- Correção extra: laço de leitura de `persistencia.c` não chama mais `fgets` depois de EOF/erro (achado do `clang --analyze`).

## Resultados reais — macOS ARM64, 2026-12-07

- `make -C api all test`: passou sem warnings; atendente **62**, persistência **118**, modelos 368, pagamento 33, memória 28, demais suítes OK.
- `UBSAN_OPTIONS=halt_on_error=1 make -C api sanitize`: passou; o servidor sanitizado também passou na suíte de API.
- `set -o pipefail; make -C api test-api </dev/null`: **132 chamadas curl**, transporte, arranque, histórico e `test_atendente_api.py` (CSV 5/6/7 colunas + reinício) passaram.
- `VERIFICAR_LEAKS=1 bash tests/test_api.sh`: servidor encerrado por SIGINT com **0 leaks**; `leaks --atExit` em `test_atendente` e `test_persistencia`: 0.
- `clang --analyze -analyzer-werror` nos .c alterados: sem diagnóstico.
- Web: `npm test` **26/26**, `typecheck`, `lint` e `prettier --check` dos arquivos alterados passaram.

Não testado: tela no navegador contra a API real e Linux. Sem push, merge ou trailer Co-authored-by.
