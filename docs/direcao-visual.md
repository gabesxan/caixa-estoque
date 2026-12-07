# Direção visual V0 — "Bip!" (CMO, 2026-12-07)

- Nome: **Bip!** — subtítulo "Caixa & Estoque".
- Estética: recibo de papel térmico limpo (creme, tinta preta, carimbo forte), com um toque de arcade no troco.
- Paleta: fundo #FAF8F4 · cards #FFFFFF · tinta #16161A · primária (verde mercadinho) #16A34A · alerta/estoque baixo #F97316 · erro #DC2626.
- Tipografia: Plus Jakarta Sans (UI) + JetBrains Mono com `tabular-nums` (códigos, preços, quantidades, troco).
- Tom do totem: papo reto de mercadinho. "Bora passar as compras?", "Bipa ou digita o código", "Ops, código não encontrado", "Esgotado na prateleira", "Troco certinho na mão".
- Microinterações (Motion):
  1. Bip: flash verde 180 ms no item novo + slide curto + pulso leve no total.
  2. Teclado: tecla afunda (scale 0.96); código errado faz shake ±6 px no campo.
  3. Troco: cédulas/moedas entram em cascata (stagger 40 ms).
- Riscos: alvos ≥ 48–56 px, contraste alto (projetor), total e botão Pagar sempre visíveis sem rolagem, acesso ao Gerente discreto no canto.
- Ideia guardada para depois (CTO): "Raio-X da Memória" — mostrar os nós do carrinho ligados; só se sobrar tempo, sem poluir o caixa.
