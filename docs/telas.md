# Telas do Bip!

Capturas feitas com a API em C de verdade rodando (dados de `api/data/produtos.csv`).

## Caixa de autoatendimento (totem)

### Tela inicial
![Tela inicial do totem](imagens/f1-totem-inicio-desktop-1366.png)

### Passando produtos
Campo de código, teclado numérico na tela e o cupom com +/−, remover, total e Pagar.
![Totem com itens no cupom](imagens/f1-totem-caixa-desktop-1366.png)

### Pagamento
Dinheiro (com valor recebido), cartão ou Pix.
![Escolha da forma de pagamento](imagens/f1-totem-pagamento-desktop-1366.png)

### Recibo
![Recibo da compra](imagens/f1-totem-recibo-desktop-1366.png)

### Troco em cédulas e moedas (algoritmo guloso)
![Recibo com troco separado em cédulas e moedas](imagens/f3-totem-troco-1366.png)

### Totem em pé (1080 × 1920)
| Passando produtos | Recibo |
|---|---|
| ![Totem em retrato](imagens/f1-totem-caixa-retrato-1080x1920.png) | ![Recibo em retrato](imagens/f1-totem-recibo-retrato-1080x1920.png) |

## Área do Gerente (estoque)

### Resumo
![Resumo do estoque com gráfico](imagens/f2-gerente-resumo-1366.png)

### Produtos
Busca, filtro "só estoque baixo", selo laranja e ações de entrada, saída, editar e remover.
![Tabela de produtos](imagens/f2-gerente-produtos-1366.png)

### Cadastro / edição
![Janela de cadastro de produto](imagens/f2-gerente-dialog-1366.png)

### Remover produto que está num carrinho aberto
A API recusa (409 `EM_USO`) para não deixar o item do carrinho apontando para memória liberada.
![Erro EM_USO](imagens/f3-gerente-em-uso-1366.png)

### Movimentações
![Histórico de movimentações](imagens/f2-gerente-movimentacoes-1366.png)

## Melhorias do caixa (versão 2)

### Produto +18 e atendente
| 1. Item +18 bloqueia o pagamento | 2. Atendente chamado (conferência +18) | 3. Item liberado, botão Pagar volta |
|---|---|---|
| ![Item +18 aguardando conferência](imagens/f6-conferencia-1366.png) | ![Atendente a caminho, motivo conferência +18](imagens/f6-atendente-idade-1366.png) | ![Item +18 liberado](imagens/f6-liberado-1366.png) |

### Pedir ajuda ao atendente
![Atendente a caminho, motivo ajuda no caixa](imagens/f6-ajuda-1366.png)

### Pagamento simulado com estados
| Escolha da forma | Cartão pendente | Pix pendente |
|---|---|---|
| ![Escolha da forma de pagamento](imagens/f6-pagamento-1366.png) | ![Cartão aguardando](imagens/f6-cartao-pendente-1366.png) | ![Pix aguardando](imagens/f6-pix-pendente-1366.png) |

| Pagamento recusado | Recibo |
|---|---|
| ![Pagamento recusado](imagens/f6-recusado-1366.png) | ![Recibo depois da aprovação](imagens/f6-recibo-1366.png) |

### Foco visível (acessibilidade)
| Totem | Gerente | Janela |
|---|---|---|
| ![Foco no totem](imagens/f5-foco-totem-caixa-1366.png) | ![Foco na tabela](imagens/f5-foco-gerente-produtos-1366.png) | ![Foco na janela](imagens/f5-foco-gerente-dialog-1366.png) |

## Melhorias do estoque (versão 2)

### Resumo com custo e aviso de gravação
| Resumo | Aviso de falha ao gravar |
|---|---|
| ![Resumo com valor a preço de custo](imagens/f7-resumo-1366.png) | ![Aviso de gravação](imagens/f7-aviso-gravacao-1366.png) |

### Produtos com custo e margem, entrada com custo
| Produtos | Entrada |
|---|---|
| ![Tabela com custo e margem](imagens/f7-produtos-1366.png) | ![Entrada com custo](imagens/f7-entrada-1366.png) |

### Saída com motivo
![Janela de saída com motivo](imagens/f9-saida-dialog-1366.png)

### Inventário
| Contagem | Resultado |
|---|---|
| ![Tela de inventário](imagens/f9-inventario-1366.png) | ![Resultado do inventário](imagens/f9-inventario-resultado-1366.png) |

### Movimentações com motivo e saldos
![Movimentações com motivo e saldos](imagens/f9-movimentacoes-1366.png)
