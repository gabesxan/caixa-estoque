"""test_inventario_api.py — motivo, observação e saldos sobrevivem ao reinício.

Sobe a API real, faz uma saída com motivo, um inventário e um chamado de
atendente, reinicia e confere em GET /api/movimentacoes que os campos da
E1/E2 voltaram do log em disco. Também confere que uma linha antiga do log
(formato da C2, sem esses campos) continua sendo lida com motivo nulo."""
import pathlib
import sys
import tempfile

from test_historico_api import chamar, iniciar, parar


def testar(binario):
    """Roda o cenário com reinício; levanta AssertionError em qualquer falha."""
    with tempfile.TemporaryDirectory(prefix="bip-inventario-") as pasta:
        raiz = pathlib.Path(pasta)
        estoque = raiz / "estoque.csv"
        vendas = raiz / "estoque.csv.vendas.csv"
        movimentos = pathlib.Path(str(estoque) + ".movimentos.csv")
        estoque.write_text("codigo;nome;preco_centavos;quantidade;estoque_minimo\nA1;Cafe;250;10;1\nB2;Pao;100;5;1\n")
        # Evento antigo (C2): 7 campos, sem motivo/observação/saldos.
        movimentos.write_text("M;1;1;100;3;A1;Cafe\n")
        processo = None
        with (raiz / "servidor.log").open("wb") as log:
            try:
                processo, porta = iniciar(binario, estoque, vendas, log)
                status, _ = chamar(porta, "POST", "/api/produtos/A1/saida",
                                   "quantidade=2&motivo=uso_interno&observacao=cafe+da+equipe")
                assert status == 200
                status, corpo = chamar(porta, "POST", "/api/inventario",
                                       "contagens=A1:6,B2:5&motivo=perda_nao_registrada&observacao=prateleira+3")
                assert status == 200 and corpo["inventario"]["ajustados"] == 1
                assert chamar(porta, "POST", "/api/atendente/chamar", "motivo=idade")[0] == 200
                parar(processo)

                processo, porta = iniciar(binario, estoque, vendas, log)
                _, dados = chamar(porta, "GET", "/api/movimentacoes")
                m = dados["movimentacoes"]
                assert [x["tipo"] for x in m] == ["atendente_chamado", "inventario", "saida", "entrada"], m
                assert m[0]["motivo"] == "idade" and m[0]["observacao"] is None
                assert (m[1]["quantidade"], m[1]["motivo"], m[1]["observacao"],
                        m[1]["saldo_anterior"], m[1]["saldo_novo"]) == (-2, "perda_nao_registrada", "prateleira 3", 8, 6), m[1]
                assert (m[2]["motivo"], m[2]["observacao"], m[2]["saldo_anterior"]) == ("uso_interno", "cafe da equipe", None)
                assert m[3]["motivo"] is None and m[3]["observacao"] is None and m[3]["quantidade"] == 3
                assert chamar(porta, "GET", "/api/produtos/A1")[1]["quantidade"] == 6
                parar(processo)
                processo = None
            finally:
                if processo is not None and processo.poll() is None:
                    processo.terminate()
                    processo.wait(timeout=5)


if __name__ == "__main__":
    testar(sys.argv[1])
    print("inventario API: motivo, observação e saldos após reinício passaram.")
