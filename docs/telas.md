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
