#!/usr/bin/env bash
# test_api.sh — teste MVC ponta a ponta com curl e CSV copiado para pasta temporária.
# Sempre encerra o próprio processo, inclusive se uma verificação falhar.
set -euo pipefail
cd "$(dirname "$0")/.."
# O supervisor cria um grupo próprio: o teto também cobre wait/traps travados.
if [ "${CAIXA_TESTE_SUPERVISIONADO:-0}" != 1 ]; then
    exec python3 tests/supervisionar.py "${TEMPO_LIMITE_TESTE_API:-60}" bash tests/test_api.sh
fi
pasta=$(mktemp -d)
servidor=""
supervisor=""
binario="$(pwd)/${API_BINARIO:-build/caixa-api}"

# Libera somente os processos e arquivos deste teste; preserva o resultado original.
limpar() {
    resultado=$?
    trap - EXIT INT TERM
    if [ -n "$servidor" ]; then kill -TERM "$servidor" 2>/dev/null || true; fi
    if [ -n "$supervisor" ]; then wait "$supervisor" 2>/dev/null || true; fi
    if [ "$resultado" -ne 0 ]; then cat "$pasta/servidor.log" 2>/dev/null || true; fi
    rm -rf "$pasta"
    exit "$resultado"
}
trap limpar EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
cp data/produtos.csv "$pasta/produtos.csv"
porta=$(python3 - <<'PY'
import socket
with socket.socket() as s:
    s.bind(('127.0.0.1', 0))
    print(s.getsockname()[1])
PY
)
if [ "${VERIFICAR_LEAKS:-0}" = 1 ]; then
    # leaks precisa iniciar diretamente o binário, sem exec de um shell do sistema.
    PORTA=1 leaks --atExit -- "$binario" "$porta" "$pasta/produtos.csv" >"$pasta/servidor.log" 2>&1 &
else
    PORTA=1 "$binario" "$porta" "$pasta/produtos.csv" >"$pasta/servidor.log" 2>&1 &
fi
supervisor=$!
# $! já é o pid exato: não dependemos de um arquivo publicado pelo processo filho.
# Antes, a API podia responder ao primeiro curl antes da leitura do arquivo de pid;
# servidor ficava vazio, e a trap esperava indefinidamente sem sinalizar a API.
if [ "${VERIFICAR_LEAKS:-0}" != 1 ]; then servidor=$supervisor; fi
pronto=0
for tentativa in $(seq 1 100); do
    if [ "${VERIFICAR_LEAKS:-0}" = 1 ]; then
        servidor=$(pgrep -P "$supervisor" || true)
    fi
    if ! kill -0 "$supervisor" 2>/dev/null; then break; fi
    if curl -fsS --max-time 1 "http://127.0.0.1:$porta/api/resumo" >/dev/null 2>&1; then pronto=1; break; fi
    sleep 0.05
done
test "$pronto" = 1
if [ "${VERIFICAR_LEAKS:-0}" = 1 ] && [ -z "$servidor" ]; then
    servidor=$(pgrep -P "$supervisor" || true)
fi
test -n "$servidor"
verificacoes=0

# Recebe método/rota/status/corpo/expressão fixa; confere HTTP, CORS e JSON real.
requisitar() {
    metodo=$1 rota=$2 esperado=$3 corpo=${4:-} expressao=${5:-True}
    argumentos=(-sS --max-time 6 -X "$metodo" -D "$pasta/cabecalhos" -o "$pasta/corpo" -w '%{http_code}')
    if [ -n "$corpo" ]; then argumentos+=(-H 'Content-Type: application/x-www-form-urlencoded' --data-raw "$corpo"); fi
    status=$(curl "${argumentos[@]}" "http://127.0.0.1:$porta$rota")
    if [ "$status" != "$esperado" ]; then
        echo "$metodo $rota: esperado $esperado, recebido $status" >&2
        cat "$pasta/corpo" >&2
        return 1
    fi
    python3 - "$pasta/cabecalhos" "$pasta/corpo" "$esperado" "$expressao" <<'PY'
import json, pathlib, sys
cabecalhos = pathlib.Path(sys.argv[1]).read_text().lower()
corpo = pathlib.Path(sys.argv[2]).read_bytes()
assert 'content-type: application/json; charset=utf-8' in cabecalhos
assert 'access-control-allow-origin: *' in cabecalhos
assert 'connection: close' in cabecalhos
comprimento = int(next(x.split(':',1)[1] for x in cabecalhos.splitlines() if x.startswith('content-length:')))
assert comprimento == len(corpo)
if sys.argv[3] == '204':
    assert not corpo
else:
    d = json.loads(corpo)
    # A expressão é escrita no próprio teste; nenhum dado HTTP vira código.
    assert eval(sys.argv[4], {'d':d,'len':len,'all':all,'sum':sum}), (sys.argv[4],d)
PY
    verificacoes=$((verificacoes + 1))
}

requisitar OPTIONS /api/produtos 204
requisitar GET /rota-inexistente 404 '' 'd["codigo"] == "ROTA_INEXISTENTE"'
requisitar PATCH /api/produtos 404 '' 'd["codigo"] == "ROTA_INEXISTENTE"'
requisitar GET /api/produtos/QAausente 404 '' 'd["codigo"] == "NAO_ENCONTRADO"'
requisitar POST /api/produtos 400 'codigo=QA1' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos 400 'codigo=7894900011518&nome=Coca+DV+errado&preco_centavos=100&quantidade=1&estoque_minimo=1' 'd["codigo"] == "EAN_INVALIDO"'
requisitar POST /api/produtos 400 'codigo=QA1&nome=Cafe&preco_centavos=abc&quantidade=10&estoque_minimo=2' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos 201 'codigo=QA1&nome=Caf%C3%A9+%22QA%22&preco_centavos=250&quantidade=10&estoque_minimo=2' 'd["nome"] == "Café \"QA\"" and d["quantidade"] == 10'
requisitar POST /api/produtos 409 'codigo=QA1&nome=Cafe&preco_centavos=250&quantidade=10&estoque_minimo=2' 'd["codigo"] == "DUPLICADO"'
requisitar POST /api/produtos 201 'codigo=QA2&nome=Cafe+baixo&preco_centavos=100&quantidade=1&estoque_minimo=2' 'd["estoque_baixo"] is True'
requisitar GET '/api/produtos?busca=cAF&baixo=1' 200 '' 'len(d["produtos"]) >= 1 and all(p["estoque_baixo"] for p in d["produtos"])'
requisitar GET '/api/produtos?busca=qa&baixo=1' 200 '' 'd["total"] == 1 and d["produtos"][0]["codigo"] == "QA2"'
requisitar GET '/api/produtos?busca=qa' 200 '' 'd["total"] == 2'
requisitar GET '/api/produtos?baixo=erro' 400 '' 'd["codigo"] == "INVALIDO"'
requisitar GET /api/produtos/QA1 200 '' 'd["preco_centavos"] == 250'
requisitar PUT /api/produtos/QA1 200 'nome=Novo+Cafe&preco_centavos=300&estoque_minimo=3' 'd["nome"] == "Novo Cafe" and d["quantidade"] == 10'
requisitar POST /api/produtos/QA1/entrada 200 'quantidade=5' 'd["quantidade"] == 15'
requisitar POST /api/produtos/QA1/saida 200 'quantidade=2&motivo=avaria' 'd["quantidade"] == 13'
requisitar POST /api/produtos/QA1/saida 409 'quantidade=99&motivo=avaria' 'd["codigo"] == "SEM_ESTOQUE"'
requisitar POST /api/produtos/QA1/entrada 400 'quantidade=-1' 'd["codigo"] == "INVALIDO"'
requisitar GET /api/carrinho 200 '' 'd["itens"] == [] and d["total_centavos"] == 0'
requisitar POST /api/carrinho/pagamento 409 'forma=pix' 'd["codigo"] == "CARRINHO_VAZIO"'
requisitar POST /api/carrinho/itens 404 'codigo=QAausente' 'd["codigo"] == "NAO_ENCONTRADO"'
requisitar POST /api/carrinho/itens 400 'codigo=7894900011518' 'd["codigo"] == "EAN_INVALIDO"'
requisitar POST /api/carrinho/itens 200 'codigo=QA1' 'd["total_centavos"] == 300 and d["itens"][0]["disponivel"] == 13'
requisitar DELETE /api/produtos/QA1 409 '' 'd["codigo"] == "EM_USO"'
requisitar POST /api/carrinho/itens 200 'codigo=QA1&quantidade=2' 'd["total_unidades"] == 3'
requisitar PUT /api/carrinho/itens/QA1 200 'quantidade=4' 'd["total_centavos"] == 1200'
requisitar PUT /api/carrinho/itens/QA1 409 'quantidade=14' 'd["codigo"] == "SEM_ESTOQUE"'
requisitar POST /api/carrinho/pagamento 400 'forma=dinheiro' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/carrinho/pagamento 400 'forma=cheque' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/carrinho/pagamento 402 'forma=dinheiro&recebido_centavos=1199' 'd["codigo"] == "PAGAMENTO_INSUFICIENTE"'
requisitar POST /api/carrinho/pagamento 201 'forma=dinheiro&recebido_centavos=2000' 'd["id"] == 1 and d["troco_centavos"] == 800 and sum(x["valor_centavos"]*x["quantidade"] for x in d["troco_detalhado"]) == 800 and all(x["quantidade"] > 0 for x in d["troco_detalhado"])'
requisitar GET /api/produtos/QA1 200 '' 'd["quantidade"] == 9'
requisitar GET /api/carrinho 200 '' 'd["itens"] == []'
requisitar POST /api/carrinho/itens 200 'codigo=QA2' 'd["total_unidades"] == 1'
requisitar PUT /api/carrinho/itens/QA2 200 'quantidade=0' 'd["itens"] == []'
requisitar POST /api/carrinho/itens 200 'codigo=QA2'
requisitar DELETE /api/carrinho/itens/QA2 200 '' 'd["itens"] == []'
requisitar POST /api/carrinho/itens 200 'codigo=QA2'
requisitar DELETE /api/carrinho 200 '' 'd["itens"] == []'
requisitar POST /api/carrinho/itens 200 'codigo=QA1'
requisitar POST /api/produtos/QA1/saida 200 'quantidade=9&motivo=avaria' 'd["quantidade"] == 0'
requisitar POST /api/carrinho/pagamento 409 'forma=pix' 'd["codigo"] == "SEM_ESTOQUE"'
requisitar POST /api/produtos/QA1/entrada 200 'quantidade=5'
requisitar POST /api/carrinho/pagamento 202 'forma=pix' 'd["pagamento"]["estado"] == "pendente" and d["pagamento"]["tentativas"] == 1 and d["pagamento"]["pix_copia_cola"] == "00020126...BIPDEMO"'
requisitar GET /api/pagamento 200 '' 'd["pagamento"]["forma"] == "pix"'
requisitar GET /api/vendas 200 '' 'd["total"] == 1'
requisitar GET /api/produtos/QA1 200 '' 'd["quantidade"] == 5'
requisitar POST /api/carrinho/itens 409 'codigo=QA1' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar PUT /api/carrinho/itens/QA1 409 'quantidade=2' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar DELETE /api/carrinho/itens/QA1 409 '' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar DELETE /api/carrinho 409 '' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar POST /api/carrinho/pagamento 409 'forma=dinheiro&recebido_centavos=500' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar POST /api/pagamento/simular 400 'resultado=outro' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/pagamento/simular 201 'resultado=aprovado' 'd["id"] == 2 and d["recebido_centavos"] == 300 and d["troco_detalhado"] == []'
requisitar GET /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar POST /api/pagamento/simular 409 'resultado=aprovado' 'd["codigo"] == "SEM_PAGAMENTO_PENDENTE"'
requisitar POST /api/carrinho/itens 200 'codigo=QA1'
requisitar POST /api/carrinho/pagamento 202 'forma=cartao' 'd["pagamento"]["estado"] == "pendente" and "pix_copia_cola" not in d["pagamento"]'
requisitar DELETE /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar GET /api/carrinho 200 '' 'd["total_unidades"] == 1'
requisitar POST /api/carrinho/pagamento 202 'forma=cartao' 'd["pagamento"]["tentativas"] == 1'
requisitar POST /api/pagamento/simular 200 'resultado=recusado' 'd["pagamento"]["estado"] == "recusado"'
requisitar GET /api/pagamento 200 '' 'd["pagamento"]["estado"] == "recusado"'
requisitar PUT /api/carrinho/itens/QA1 200 'quantidade=1' 'd["total_unidades"] == 1'
requisitar POST /api/carrinho/pagamento 202 'forma=cartao' 'd["pagamento"]["tentativas"] == 2'
requisitar POST /api/pagamento/simular 201 'resultado=aprovado' 'd["id"] == 3 and d["troco_centavos"] == 0'
requisitar GET /api/vendas 200 '' 'all(v["demonstracao"] is True for v in d["vendas"]) and d["total"] == 3 and d["vendas"][0]["id"] == 3 and d["vendas"][2]["itens"][0]["nome"] == "Novo Cafe"'
requisitar GET /api/resumo 200 '' 'd["total_vendas"] == 3 and d["faturamento_centavos"] == 1800'
requisitar DELETE /api/produtos/QA2 200 '' 'd["mensagem"] == "Produto removido"'
requisitar GET /api/movimentacoes 200 '' 'd["movimentacoes"][0]["tipo"] == "remocao"'
requisitar DELETE /api/produtos/QA2 404 '' 'd["codigo"] == "NAO_ENCONTRADO"'
requisitar GET /api/produtos/QA1/entrada 404 '' 'd["codigo"] == "ROTA_INEXISTENTE"'
requisitar POST /api/carrinho/itens 400 'codigo=QA1&quantidade=1&quantidade=2' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/carrinho/itens 400 'codigo=QA1%00' 'd["codigo"] == "INVALIDO"'
# Custo de compra: cadastro, entrada com custo (média ponderada), edição e resumo.
requisitar POST /api/produtos 201 'codigo=QA3&nome=Custo+teste&preco_centavos=1000&quantidade=10&estoque_minimo=2&custo_centavos=600' 'd["custo_centavos"] == 600 and d["margem_bp"] == 4000'
requisitar POST /api/produtos 201 'codigo=QA4&nome=Sem+custo&preco_centavos=500&quantidade=4&estoque_minimo=1' 'd["custo_centavos"] == 0 and d["margem_bp"] is None'
requisitar POST /api/produtos 400 'codigo=QA5&nome=Ruim&preco_centavos=500&quantidade=1&estoque_minimo=0&custo_centavos=-1' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos 400 'codigo=QA6&nome=Ruim&preco_centavos=500&quantidade=1&estoque_minimo=0&custo_centavos=abc' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/entrada 200 'quantidade=10&custo_centavos=800' 'd["quantidade"] == 20 and d["custo_centavos"] == 700'
requisitar POST /api/produtos/QA3/entrada 200 'quantidade=5' 'd["quantidade"] == 25 and d["custo_centavos"] == 700'
requisitar PUT /api/produtos/QA3 200 'nome=Custo+teste&preco_centavos=1000&estoque_minimo=2&custo_centavos=500' 'd["custo_centavos"] == 500 and d["margem_bp"] == 5000'
requisitar PUT /api/produtos/QA3 200 'nome=Custo+teste&preco_centavos=1000&estoque_minimo=2' 'd["custo_centavos"] == 500'
requisitar GET /api/resumo 200 '' 'd["produtos_sem_custo"] >= 2 and d["valor_estoque_custo_centavos"] >= 12500'

# Aprovação também reconfere estoque modificado pela gestão enquanto aguardava.
requisitar POST /api/carrinho/itens 200 'codigo=QA1'
requisitar POST /api/carrinho/pagamento 202 'forma=pix'
requisitar POST /api/produtos/QA1/saida 200 'quantidade=3&motivo=avaria'
requisitar POST /api/pagamento/simular 409 'resultado=aprovado' 'd["codigo"] == "SEM_ESTOQUE"'
requisitar GET /api/pagamento 200 '' 'd["pagamento"]["estado"] == "recusado"'
requisitar GET /api/vendas 200 '' 'd["total"] == 3'
requisitar POST /api/produtos/QA1/entrada 200 'quantidade=3'
requisitar DELETE /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar DELETE /api/carrinho 200 '' 'd["itens"] == []'
requisitar DELETE /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar GET /api/movimentacoes 200 '' 'all(x in [m["tipo"] for m in d["movimentacoes"]] for x in ["pagamento_recusado", "pagamento_desistido"])'

# C3 — produto +18 e atendente (simulação, sem login).
requisitar POST /api/produtos 400 'codigo=QA7&nome=Ruim&preco_centavos=500&quantidade=1&estoque_minimo=0&restrito_idade=2' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos 400 'codigo=QA7&nome=Ruim&preco_centavos=500&quantidade=1&estoque_minimo=0&restrito_idade=true' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos 201 'codigo=QA18&nome=Cerveja+QA&preco_centavos=600&quantidade=10&estoque_minimo=1&restrito_idade=1' 'd["restrito_idade"] is True'
requisitar POST /api/produtos 201 'codigo=QA19&nome=Vinho+QA&preco_centavos=3000&quantidade=5&estoque_minimo=1&restrito_idade=1' 'd["restrito_idade"] is True'
requisitar GET /api/produtos/QA1 200 '' 'd["restrito_idade"] is False'
requisitar PUT /api/produtos/QA19 200 'nome=Vinho+QA&preco_centavos=3000&estoque_minimo=1' 'd["restrito_idade"] is True'
requisitar POST /api/atendente/chamar 400 'motivo=outro' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/atendente/chamar 400 '' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/atendente/chamar 200 'motivo=ajuda' 'd["atendimento"] == {"motivo": "ajuda", "estado": "chamado"} and d["pendente_atendente"] is False'
requisitar POST /api/atendente/liberar 200 '' 'd["atendimento"] is None'
requisitar POST /api/carrinho/itens 200 'codigo=QA1' 'd["itens"][0]["restrito_idade"] is False and d["itens"][0]["liberado"] is False and d["pendente_atendente"] is False'
requisitar POST /api/carrinho/itens 200 'codigo=QA18&quantidade=2' 'd["itens"][1]["restrito_idade"] is True and d["itens"][1]["liberado"] is False and d["pendente_atendente"] is True'
requisitar POST /api/carrinho/pagamento 409 'forma=dinheiro&recebido_centavos=5000' 'd["codigo"] == "AGUARDANDO_ATENDENTE"'
requisitar POST /api/carrinho/pagamento 409 'forma=cartao' 'd["codigo"] == "AGUARDANDO_ATENDENTE"'
requisitar POST /api/carrinho/pagamento 409 'forma=pix' 'd["codigo"] == "AGUARDANDO_ATENDENTE"'
requisitar GET /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar POST /api/atendente/chamar 200 'motivo=idade' 'd["atendimento"]["motivo"] == "idade" and d["pendente_atendente"] is True'
requisitar POST /api/atendente/liberar 200 '' 'd["atendimento"] is None and d["pendente_atendente"] is False and d["itens"][1]["liberado"] is True'
requisitar POST /api/carrinho/itens 200 'codigo=QA19' 'd["itens"][2]["liberado"] is False and d["pendente_atendente"] is True'
requisitar POST /api/carrinho/pagamento 409 'forma=dinheiro&recebido_centavos=9000' 'd["codigo"] == "AGUARDANDO_ATENDENTE"'
requisitar POST /api/atendente/liberar 200 '' 'all(i["liberado"] for i in d["itens"] if i["restrito_idade"]) and d["pendente_atendente"] is False'
# Com pagamento pendente, chamar/liberar não mexem no carrinho e seguem permitidos.
requisitar POST /api/carrinho/pagamento 202 'forma=cartao' 'd["pagamento"]["estado"] == "pendente"'
requisitar POST /api/atendente/chamar 200 'motivo=ajuda' 'd["atendimento"]["motivo"] == "ajuda"'
requisitar POST /api/atendente/liberar 200 '' 'd["atendimento"] is None'
requisitar POST /api/pagamento/simular 201 'resultado=aprovado' 'd["total_centavos"] == 4500'
requisitar GET /api/carrinho 200 '' 'd["itens"] == [] and d["atendimento"] is None'
requisitar GET /api/produtos/QA18 200 '' 'd["quantidade"] == 8'
# A liberação é do ITEM: o próximo cliente com o mesmo produto volta a esperar.
requisitar POST /api/carrinho/itens 200 'codigo=QA18' 'd["pendente_atendente"] is True'
requisitar POST /api/atendente/chamar 200 'motivo=idade' 'd["atendimento"]["motivo"] == "idade"'
requisitar DELETE /api/carrinho 200 '' 'd["itens"] == [] and d["atendimento"] is None and d["pendente_atendente"] is False'
# Editar para +18 um produto que já está no carrinho bloqueia na hora (ponteiro para o estoque).
requisitar POST /api/carrinho/itens 200 'codigo=QA1' 'd["pendente_atendente"] is False'
requisitar PUT /api/produtos/QA1 200 'nome=Novo+Cafe&preco_centavos=300&estoque_minimo=3&restrito_idade=1' 'd["restrito_idade"] is True'
requisitar GET /api/carrinho 200 '' 'd["pendente_atendente"] is True'
requisitar PUT /api/produtos/QA1 200 'nome=Novo+Cafe&preco_centavos=300&estoque_minimo=3&restrito_idade=0' 'd["restrito_idade"] is False'
requisitar DELETE /api/carrinho 200 '' 'd["itens"] == []'
requisitar GET /api/movimentacoes 200 '' 'all(x in [m["tipo"] for m in d["movimentacoes"]] for x in ["atendente_chamado", "atendente_liberado"])'

# E2 — saída exige motivo; observação opcional (até 100 bytes, sem ';' nem quebra).
requisitar POST /api/produtos/QA3/saida 400 'quantidade=1' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/saida 400 'quantidade=1&motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/saida 400 'quantidade=1&motivo=quebrou' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/saida 400 'quantidade=1&motivo=avaria&observacao=a%3Bb' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/saida 400 'quantidade=1&motivo=avaria&observacao=a%0Ab' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/produtos/QA3/saida 400 "quantidade=1&motivo=avaria&observacao=$(printf 'x%.0s' $(seq 1 101))" 'd["codigo"] == "INVALIDO"'
requisitar GET /api/produtos/QA3 200 '' 'd["quantidade"] == 25'
requisitar POST /api/produtos/QA3/saida 200 "quantidade=1&motivo=vencimento&observacao=$(printf 'x%.0s' $(seq 1 100))" 'd["quantidade"] == 24'
requisitar POST /api/produtos/QA3/saida 200 'quantidade=1&motivo=avaria&observacao=caixa+amassada' 'd["quantidade"] == 23'
requisitar GET /api/movimentacoes 200 '' 'd["movimentacoes"][0] == {**d["movimentacoes"][0], "tipo": "saida", "motivo": "avaria", "observacao": "caixa amassada", "saldo_anterior": None, "saldo_novo": None} and len(d["movimentacoes"][1]["observacao"]) == 100'
requisitar POST /api/produtos/QA3/entrada 200 'quantidade=2' 'd["quantidade"] == 25'
requisitar GET /api/movimentacoes 200 '' 'd["movimentacoes"][0]["motivo"] is None and d["movimentacoes"][0]["observacao"] is None'

# E1 — inventário: valida tudo antes de aplicar; diferença com sinal.
requisitar POST /api/inventario 400 'contagens=QA3:20' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 400 'contagens=QA3:20&motivo=vencimento' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 400 'motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 404 'contagens=QA3:1,QAausente:1&motivo=erro_contagem' 'd["codigo"] == "NAO_ENCONTRADO"'
requisitar POST /api/inventario 400 'contagens=QA3:1,QA4:abc&motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 400 'contagens=QA3:1,QA3:2&motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 400 'contagens=QA3:-1&motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar POST /api/inventario 400 'contagens=QA3:100001&motivo=erro_contagem' 'd["codigo"] == "INVALIDO"'
requisitar GET /api/produtos/QA3 200 '' 'd["quantidade"] == 25'
requisitar POST /api/inventario 200 'contagens=QA3:20,QA4:4,QA19:9&motivo=erro_contagem' 'd["inventario"]["conferidos"] == 3 and d["inventario"]["ajustados"] == 2 and d["inventario"]["motivo"] == "erro_contagem" and d["inventario"]["observacao"] is None and [(i["codigo"], i["saldo_anterior"], i["contagem"], i["diferenca"]) for i in d["inventario"]["itens"]] == [("QA3", 25, 20, -5), ("QA4", 4, 4, 0), ("QA19", 4, 9, 5)]'
requisitar GET /api/produtos/QA3 200 '' 'd["quantidade"] == 20'
requisitar GET /api/produtos/QA19 200 '' 'd["quantidade"] == 9'
requisitar GET /api/movimentacoes 200 '' '[(m["tipo"], m["codigo"], m["quantidade"], m["motivo"], m["saldo_anterior"], m["saldo_novo"]) for m in d["movimentacoes"][:2]] == [("inventario", "QA19", 5, "erro_contagem", 4, 9), ("inventario", "QA3", -5, "erro_contagem", 25, 20)]'
requisitar POST /api/inventario 200 'contagens=QA3:20&motivo=perda_nao_registrada&observacao=conferido+duas+vezes' 'd["inventario"]["ajustados"] == 0 and d["inventario"]["observacao"] == "conferido duas vezes"'
# Com pagamento pendente (C4), o inventário é recusado e nada muda.
requisitar POST /api/carrinho/itens 200 'codigo=QA3'
requisitar POST /api/carrinho/pagamento 202 'forma=pix'
requisitar POST /api/inventario 409 'contagens=QA3:0&motivo=avaria' 'd["codigo"] == "PAGAMENTO_PENDENTE"'
requisitar GET /api/produtos/QA3 200 '' 'd["quantidade"] == 20'
requisitar DELETE /api/pagamento 200 '' 'd["pagamento"] is None'
requisitar DELETE /api/carrinho 200 '' 'd["itens"] == []'

# Testa fragmentação TCP, limites, timeout e SIGINT durante um pedido incompleto.
# Apaga apenas a cópia do disco: o SIGINT deve recuperá-la a partir da memória.
printf 'codigo;nome;preco_centavos;quantidade;estoque_minimo\n' > "$pasta/produtos.csv"
python3 tests/test_transporte.py "$porta" "$servidor"
wait "$supervisor"
servidor=""
supervisor=""
if [ "${VERIFICAR_LEAKS:-0}" = 1 ]; then
    grep -F '0 leaks for 0 total leaked bytes' "$pasta/servidor.log"
fi
if grep -E 'ERROR: AddressSanitizer|runtime error:' "$pasta/servidor.log"; then exit 1; fi
grep -Fx 'QA1;Novo Cafe;300;2;3;0;0' "$pasta/produtos.csv" >/dev/null
grep -Fx 'QA18;Cerveja QA;600;8;1;0;1' "$pasta/produtos.csv" >/dev/null
python3 tests/test_arranque.py "$binario"
python3 tests/test_historico_api.py "$binario"
python3 tests/test_atendente_api.py "$binario"
python3 tests/test_inventario_api.py "$binario"
echo "API: $verificacoes chamadas curl passaram; transporte e encerramento passaram."
