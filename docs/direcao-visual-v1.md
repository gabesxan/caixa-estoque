# Direção visual V1 — melhorias do caixa (CMO, 2026-12-07)

Complementa `direcao-visual.md`. Regra geral: só a ação do cliente usa verde cheio #16A34A.

## 1. Pagamento simulado (cartão e Pix)
- Selo no topo do card de Pagamento e do Recibo: pílula #F3EFE6, borda tracejada, ícone de info — "Pagamento de demonstração · sem cobrança real".
- Pendente cartão: ícone de maquininha — "Aguardando a maquininha..." / "Encoste ou insira o cartão no leitor".
- Pendente Pix: QR fictício + copia-e-cola de exemplo — "Aponte a câmera pro QR Pix" / "Assim que cair, o recibo sai na hora".
- Recusado: faixa #DC2626 com ícone — "Pagamento não autorizado" / "Confira o saldo ou tente outra forma"; botões "Tentar de novo" e "Trocar forma de pagamento".
- Painel do professor: faixa abaixo de linha tracejada no rodapé do pendente, fundo #F3EFE6, título "Painel da demonstração (professor)", botões outline compactos "Simular aprovado" / "Simular recusado".

## 2. Atendente e +18
- Botão "Chamar atendente" no cabeçalho, ao lado de "Gerente", ícone de campainha, alvo ≥ 48 px, borda #16161A.
- Overlay "Atendente a caminho!" sem perder o carrinho; badge do motivo ("Motivo: Ajuda no caixa" / "Motivo: Conferência +18"); "Pode aguardar aqui no caixa que já vem alguém"; botão "Confirmar liberação (atendente)" (simulação, sem login).
- Item +18 no cupom: selo laranja #F97316 com ícone "+18 · Conferência". Com +18 pendente: faixa âmbar acima do botão principal "Tem item +18 no cupom — chame o atendente para liberar o pagamento" e ação principal vira "Chamar atendente (+18)". Liberado: selo verde "Liberado +18" com check.

## 3. Código inválido
"Código inválido — confira os números ou o dígito verificador" — mesmo tratamento do erro de scan (ícone, borda #DC2626, shake ±6 px).

## 4. Falha ao salvar (Gerente)
Banner fino no topo: fundo #FFF7ED, borda #F97316, ícone — "Alteração feita na memória, mas não deu pra salvar no disco agora", com "×".

## 5. Acessibilidade
- Foco visível: anel 3 px #16161A com 2 px de respiro em botões, teclas e inputs.
- Nunca só cor: todo status combina cor + ícone + texto.
- Texto principal #16161A; secundário no mínimo #4B4B55.

## Riscos
- Painel do professor e selo de demo não podem ter o peso dos botões do cliente.
- Pagamento/Recibo não podem cortar o botão principal em 1366×768.
