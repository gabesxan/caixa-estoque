# Base de demonstração do Bip! — `api/data/produtos-demo.csv`

Base de exemplo com 65 produtos de supermercado brasileiro (60 de consumo geral e 5 bebidas alcoólicas +18), com códigos de barras reais, para mostrar o caixa e o estoque em aula. O arquivo `api/data/produtos.csv` (fictício, usado pelos testes) não muda.

## De onde vieram os códigos

- **Fonte:** [Open Food Facts](https://world.openfoodfacts.org), base colaborativa de produtos alimentícios. A consulta foi feita pela API pública, sem chave.
- **Data da consulta:** 2026-12-07.
- **Como:** buscamos produtos por marca no Brasil e conferimos cada código no endpoint de produto (`/api/v2/product/<código>.json`). Só entrou código com **status "product found"** e com **dígito verificador correto** (EAN-8 ou EAN-13, a mesma regra da C1).
- **Licença:** os dados do Open Food Facts são licenciados sob a [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Ao reutilizar esta base, cite: *"Dados: Open Food Facts (https://world.openfoodfacts.org), ODbL 1.0"*.
- **Nomes:** os nomes do CSV são curtos e foram escritos por nós (marca + tamanho). Não são cópias fiéis do Open Food Facts.

> **Aviso:** **preços, quantidades e custos são fictícios** (plausíveis, em centavos). Não representam preço de mercado nem estoque real. O `custo_centavos` (6ª coluna) fica entre 60% e 74% do preço, só para mostrar a margem.

> **+18 (C3):** 5 bebidas alcoólicas estão marcadas com `restrito_idade = 1` (Cerveja Heineken Original, Heineken 350ml, Budweiser 269ml, Cerveja Skol 350 e Cerveja Brahma). Os outros 60 produtos têm `0`. Ao passar um deles no carrinho, o pagamento fica em `AGUARDANDO_ATENDENTE` até o atendente liberar com `POST /api/atendente/liberar`.

## Números da verificação

| Item | Quantidade |
|---|---|
| Códigos consultados no Open Food Facts | 63 |
| Encontrados (product found, DV correto) | 61 |
| Descartados (não encontrados, 404) | 2 (Creme Dental Colgate 180g, Dove Original 50ml) |
| Encontrados mas fora do CSV (limite de 60) | 1 (Nescau 670g, repetia o achocolatado) |
| Linhas no CSV | 65 (60 da J4 + 5 bebidas +18) |
| Estoque baixo na demo | 5 |

Todos os 65 códigos do CSV têm DV correto (conferido localmente) e foram confirmados como "product found".

**Bebidas +18 (J5):** buscamos 10 marcas alcoólicas no Brasil (Heineken, Brahma, Skol, Budweiser, Amstel, Stella Artois, Corona, Ypioca, Smirnoff e Casillero del Diablo). Conferimos 6 códigos com prefixo 789: todos "product found" e DV correto. Entraram 5 (Cerveja Heineken Original, Heineken 350ml, Budweiser 269ml, Cerveja Skol 350, Cerveja Brahma). Heineken Original e Brahma não têm tamanho no OFF, então o nome traz só o tipo; Skol traz "350" sem unidade. Descartados: Ypioca Castanheira (o OFF não diz que é cachaça); Heineken Zero e Corona Cero (sem álcool). Smirnoff teve 0 resultados; Casillero del Diablo deu 503 e não foi conferido.

**Marcas trocadas:** Omo, Ypê e Trakinas não apareceram nas buscas. No lugar, usamos Lacta/Bis, Oreo, Negresco, Itambé, Sadia, Heinz, Knorr, Fanta, Sprite, Del Valle e Turma da Mônica, todos confirmados no Open Food Facts. Toddy, Nescau, Nestlé, Camil e Tio João já estavam na lista.

**Não encontrados ou não consultados:** Bombril teve 0 resultados. Veja e Lux deram 503 e não foram conferidos. Por isso a demo tem pouca **limpeza**: nenhum produto de limpeza entrou no CSV. A Colgate saiu por 404. Esse é o ponto fraco da base.

## Como rodar a demo

Use uma cópia em `/tmp`, para não alterar o CSV do repositório:

```sh
make -C api all
cp api/data/produtos-demo.csv /tmp/produtos-demo.csv
./api/build/caixa-api 8080 /tmp/produtos-demo.csv
```

Depois, abra `http://127.0.0.1:8080/api/resumo`. Deve mostrar `"total_produtos":65` e `"produtos_estoque_baixo":5`. Para encerrar, use Ctrl+C. Com as bebidas +18 incluídas, o total passa a ser `65`.

## Códigos para bipar ou digitar

Para usar no caixa (`POST /api/carrinho/itens` ou o front), estes são bons exemplos:

| Código (EAN) | Produto (no CSV) | Estoque inicial |
|---|---|---|
| 7894900011517 | Coca-Cola 2L | 24 |
| 7891000412855 | Nescau Achocolatado 350g | 15 |
| 7891000325858 | Leite em Pó Ninho Integral 380g | 12 |
| 7893500018469 | Arroz Parboilizado Tio João 1kg | 22 |
| 7896089011982 | Café Pilão Tradicional 250g | 19 |
| 7622210575999 | Bis Branco 100,8g | 14 |
| 7891000248768 | Kit Kat 41,5g | 40 |
| 7896045523412 | Heineken 350ml (+18) | 24 |
| 7891991011877 | Budweiser 269ml (+18) | 18 |
| 7896102503708 | Ketchup Heinz Tradicional 397g | 11 |
| 7891079012130 | Miojo Carne Nissin 88g | 60 |
| 7891000241356 | Biscoito Passatempo Chocolate 130g | 22 |

Para ver o alerta de estoque baixo, use um destes (estoque abaixo do mínimo): **Arroz Integral Tio João 1kg**, **Lamen Galinha Caipira Nissin 85g**, **Pão de Forma Panco 500g**, **Batata Pringles Original 104g** e **Café Pilão Espresso 500g**.
