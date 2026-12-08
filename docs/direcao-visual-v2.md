# Direção visual V2 — melhorias do estoque (CMO, 2026-12-07)

## 1. Inventário — aba nova "Inventário"
- Ao lado de Resumo, Produtos, Movimentações e Últimas vendas.
- Filtro rápido: "Todos" ou seleção por checkbox. Tabela: Produto | No sistema | Contagem física (input largo, JetBrains Mono) | Diferença.
- Diferença sem acusar: `0` "Bateu"; `+N` verde #15803D "Sobra (+N)"; `-N` laranja #F97316 com texto #16161A "Diferença (-N)". Subtítulo: "Divergências servem apenas para acertar o saldo da prateleira." Nunca vermelho, nunca "furto"/"desvio".
- Rodapé fixo: "Motivo do ajuste" obrigatório (Erro de contagem, Perda não registrada, Avaria, Outro) + observação opcional + "Confirmar inventário".
- Depois de confirmar: card fixo no topo "Inventário registrado! · X conferidos · Y ajustados", item a item "de A para B · Motivo", botão "Nova conferência". Nada de toast passageiro.

## 2. Saída com motivo obrigatório
- Dialog: quantidade + "Motivo da saída" (Avaria, Vencimento, Uso interno, Outro) + "Observação" (recomendada em Outro). "Registrar saída" só habilita com motivo.
- Movimentações com ícone + texto: Venda (carrinho, verde), Entrada (seta cima, verde), Saída (seta baixo, laranja, "Saída · Avaria"), Inventário (prancheta, neutro escuro + motivo), Cadastro (mais, neutro), Remoção (lixeira, vermelho).

## 3. Custo e margem
- Cadastro/edição: "Custo unitário (R$)" — "Opcional · Ex.: 3,20".
- Entrada: "Custo desta entrada (R$)" — "Se preencher, atualiza o custo do produto".
- Tabela: coluna "MARGEM BRUTA" (`+38,5%`, ou `— sem custo` em #4B4B55).
- Resumo: "Valor em estoque (venda)" e abaixo "A custo: R$ X,XX". Nunca chamar de "Lucro".

## Riscos
- Tabela de produtos apertada em 1366×768 com a coluna nova: cabeçalhos curtos e tabular-nums.
- Confundir margem bruta com lucro líquido na apresentação.
