# Bip! — Front-end (Caixa & Estoque)

Interface web do totem de autoatendimento **Bip!** em React 18 + TypeScript + Vite, conectada à API em C (`/api/*` via proxy do Vite para `http://127.0.0.1:8080`).

## Arquitetura MVC

O código está separado em quatro camadas claras para facilitar o estudo e a manutenção:

- **`src/models/`** — *Model*: tipos do contrato da API (`Produto`, `Carrinho`, `Venda`, `ErroApi`) e funções puras de formatação, validação e tradução de erros (sem React e sem rede).
- **`src/services/api.ts`** — *Service*: único arquivo que usa `fetch`. Envia corpos em `application/x-www-form-urlencoded`, interpreta o JSON de resposta e transforma `{ erro, codigo }` em `ErroApi`.
- **`src/controllers/`** — *Controller*: hooks React (`useCaixa` para o totem e `useEstoque` para o gerente) que guardam o estado da tela, chamam o `service` e expõem ações simples para as views.
- **`src/views/`** — *View*: páginas e componentes de apresentação. Recebem dados e callbacks prontos do controller e não fazem chamadas HTTP diretas.

## Comandos

```bash
npm install      # instala dependências
npm run dev      # inicia o servidor de desenvolvimento (proxy /api -> 127.0.0.1:8080)
npm run test     # executa os testes Vitest + Testing Library
npm run lint     # valida regras de ESLint
npm run typecheck # valida tipos TypeScript
npm run build    # gera o bundle de produção em dist/
```
