# Acessibilidade — Bip! (Fatia C5)

Registro das verificações e garantias de acessibilidade implementadas no totem (`/`) e na área do gerente (`/gerente`), seguindo a direção visual V1 (`docs/direcao-visual-v1.md`, seção 5).

## O que foi implementado e verificado

1. **Navegação completa por teclado**:
   - Ordem de `Tab` lógica em todas as etapas do totem e nas abas/tabela do gerente.
   - `Enter` bipa o código no campo do totem; teclado numérico na tela 100% operável por `Tab` + `Enter`/`Space`.
   - Abas do gerente (`role="tablist"`) aceitam setas `ArrowLeft`/`ArrowRight` além de `Tab`/`Enter`.
   - `Esc` fecha todos os modais Radix (`ProdutoDialog`, `MovimentoDialog`, `ConfirmarRemocaoDialog`) e o foco retorna automaticamente ao botão que abriu o modal (validado no Playwright: `Novo produto`).
   - Gestão de foco entre etapas do totem: início foca `"Começar compras"`; passando mantém foco em `#campo-codigo-totem` após cada bip (válido ou inválido); pagamento foca o cabeçalho da seção; recibo foca `"Recibo Bip! #..."`; `"Nova compra"` devolve o foco ao botão inicial.
2. **Foco visível**:
   - Anel `:focus-visible` de `3 px` sólido `#16161A` com `2 px` de respiro (`outline-offset: 2px`) em botões, links, teclas e inputs (`web/src/styles/tokens.css`).
   - Evidências em `docs/imagens/f5-foco-totem-caixa-1366.png`, `f5-foco-gerente-produtos-1366.png` e `f5-foco-gerente-dialog-1366.png`.
3. **Rótulos acessíveis e hierarquia**:
   - Todos os botões só com ícone (`+`, `−`, remover, editar, fechar aviso) possuem `aria-label` descritivo com o nome do produto.
   - Todos os inputs têm `<label htmlFor>` ou `aria-label` explícito; todos os `MaterialIcon` decorativos usam `aria-hidden="true"`.
   - Todas as rotas e etapas possuem um `<h1>` (visível ou `.sr-only`) para hierarquia semântica correta.
4. **Regiões `aria-live` e status nunca só por cor**:
   - Total do carrinho anunciado em `aria-live="polite" aria-atomic="true"`; erros do totem, pagamento e gerente anunciados em `aria-live="assertive" aria-atomic="true"` (`role="alert"`); avisos de sucesso em `aria-live="polite"` (`role="status"`).
   - Todos os status (estoque baixo no KPI e na tabela, erros, sucessos e badges de movimentação) combinam cor + ícone + texto.
5. **Contraste (WCAG AA) e auditoria automatizada (`@axe-core/playwright`)**:
   - Texto principal `#16161A`; texto secundário mínimo `#4B4B55`.
   - Ajustes de contraste AA (`>= 4.5:1`) aplicados em `.carimbo-pago`, `.troco-ficha.cedula`, `.btn-novo-produto` e `.btn-bipar` (`#15803D` com texto `#FFFFFF` = 5.02:1) e `.troco-ficha.moeda` (`#16161A` sobre `#F97316` = 6.59:1).
   - Auditoria `@axe-core/playwright` contra a API real em C em **7 telas** (`totem-inicio`, `totem-passando`, `totem-pagamento`, `totem-recibo`, `gerente-resumo`, `gerente-produtos`, `gerente-dialog`): **0 violações** (`0 critical`, `0 serious`, `0 moderate`, `0 minor`).

## Como testar

1. **Testes unitários e de teclado (Vitest + Testing Library)**:
   ```bash
   cd web
   npm run test
   ```
   O teste `permite passar produto e pagar usando apenas o teclado (Enter e Tab)` em `web/src/views/pages/TotemPage.test.tsx` percorre início → bipar → pagar → recibo → nova compra sem nenhum clique de mouse.
2. **Auditoria automatizada com `@axe-core/playwright` (sem alterar `web/package.json`)**:
   - Subir a API em C (`cp api/data/produtos.csv /tmp/bip-produtos-c5.csv && ./api/build/caixa-api 8080 /tmp/bip-produtos-c5.csv`) e o front (`npm run dev` em `web/`).
   - Rodar `@axe-core/playwright` a partir de uma pasta temporária em `/tmp` contra `http://127.0.0.1:5173` e `/gerente`.

## O que NÃO foi verificado

- **Leitor de tela real** (VoiceOver no macOS, NVDA ou JAWS no Windows): a estrutura ARIA (`aria-live`, `role`, `aria-label`, ordem de foco) foi verificada via DOM, Testing Library e `axe-core`, mas não foi ouvida em um leitor de tela real.
- **Navegação por voz, switch control ou ampliação de 200%/400% do navegador** em ambiente físico de totem.
- **Teste com usuários com deficiência** (usabilidade assistiva real).
