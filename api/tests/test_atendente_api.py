"""test_atendente_api.py — CSV com 5, 6 e 7 colunas e +18 que sobrevive ao reinício.

Sobe a API real três vezes, uma para cada formato de arquivo de estoque, e
confere pelo HTTP que: arquivos antigos carregam com restrito_idade = false;
o formato novo carrega o +18 e bloqueia o pagamento; e uma edição para +18
é gravada na 7ª coluna e volta igual depois de reiniciar."""
import pathlib
import sys
import tempfile

from test_historico_api import chamar, iniciar, parar

CABECALHO_5 = "codigo;nome;preco_centavos;quantidade;estoque_minimo\n"
CABECALHO_6 = CABECALHO_5.rstrip("\n") + ";custo_centavos\n"
CABECALHO_7 = CABECALHO_6.rstrip("\n") + ";restrito_idade\n"


def subir(binario, raiz, nome, conteudo, log):
    """Grava o CSV pedido e sobe a API sobre ele; devolve processo, porta e caminho."""
    estoque = raiz / nome
    estoque.write_text(conteudo)
    processo, porta = iniciar(binario, estoque, raiz / (nome + ".vendas.csv"), log)
    return processo, porta, estoque


def testar(binario):
    """Roda os três formatos e o reinício; levanta AssertionError em qualquer falha."""
    with tempfile.TemporaryDirectory(prefix="bip-atendente-") as pasta:
        raiz = pathlib.Path(pasta)
        processo = None
        with (raiz / "servidor.log").open("wb") as log:
            try:
                # 5 colunas: sem custo e sem restrito → os dois valem 0.
                processo, porta, _ = subir(binario, raiz, "cinco.csv", CABECALHO_5 + "CINCO1;Pao;100;5;1\n", log)
                status, produto = chamar(porta, "GET", "/api/produtos/CINCO1")
                assert status == 200 and produto["restrito_idade"] is False and produto["custo_centavos"] == 0
                parar(processo)

                # 6 colunas (E3): custo lido, restrito = 0.
                processo, porta, _ = subir(binario, raiz, "seis.csv", CABECALHO_6 + "SEIS1;Pao;100;5;1;60\n", log)
                status, produto = chamar(porta, "GET", "/api/produtos/SEIS1")
                assert status == 200 and produto["restrito_idade"] is False and produto["custo_centavos"] == 60
                parar(processo)

                # 7 colunas: o +18 vem do arquivo e trava o pagamento em dinheiro.
                processo, porta, estoque = subir(binario, raiz, "sete.csv",
                                                 CABECALHO_7 + "CERV1;Cerveja;600;5;1;350;1\nPAO1;Pao;100;5;1;60;0\n", log)
                assert chamar(porta, "GET", "/api/produtos/CERV1")[1]["restrito_idade"] is True
                assert chamar(porta, "GET", "/api/produtos/PAO1")[1]["restrito_idade"] is False
                assert chamar(porta, "POST", "/api/carrinho/itens", "codigo=CERV1")[0] == 200
                status, erro = chamar(porta, "POST", "/api/carrinho/pagamento", "forma=dinheiro&recebido_centavos=1000")
                assert status == 409 and erro["codigo"] == "AGUARDANDO_ATENDENTE"
                assert chamar(porta, "DELETE", "/api/carrinho")[0] == 200
                # Marca o pão como +18 pela edição: a gravação usa a 7ª coluna.
                status, produto = chamar(porta, "PUT", "/api/produtos/PAO1",
                                         "nome=Pao&preco_centavos=100&estoque_minimo=1&restrito_idade=1")
                assert status == 200 and produto["restrito_idade"] is True
                parar(processo)
                texto = estoque.read_text()
                assert texto.startswith(CABECALHO_7) and "PAO1;Pao;100;5;1;60;1\n" in texto, texto

                # Reinício: o +18 voltou do disco.
                processo, porta = iniciar(binario, estoque, raiz / "sete.csv.vendas.csv", log)
                assert chamar(porta, "GET", "/api/produtos/PAO1")[1]["restrito_idade"] is True
                parar(processo)
                processo = None
            finally:
                if processo is not None and processo.poll() is None:
                    processo.terminate()
                    processo.wait(timeout=5)


if __name__ == "__main__":
    testar(sys.argv[1])
    print("atendente API: CSV 5/6/7 colunas e reinício passaram.")
