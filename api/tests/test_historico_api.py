"""test_historico_api.py — pagamento, reinício e falha real de permissão em disco."""
import json
import os
import pathlib
import signal
import socket
import subprocess
import sys
import tempfile
import time


def chamar(porta, metodo, rota, corpo=None):
    """Chama curl com teto, devolvendo status e JSON; nenhum dado recebido vira código."""
    argumentos = ["curl", "-sS", "--max-time", "5", "-X", metodo, "-w", "\n%{http_code}"]
    if corpo is not None:
        argumentos += ["-H", "Content-Type: application/x-www-form-urlencoded", "--data-raw", corpo]
    resposta = subprocess.run(argumentos + [f"http://127.0.0.1:{porta}{rota}"],
                              capture_output=True, check=True, timeout=6).stdout
    dados, status = resposta.rsplit(b"\n", 1)
    return int(status), json.loads(dados)


def iniciar(binario, estoque, vendas, log):
    """Inicia API em porta alta, aguardando prontidão; retorna processo e porta."""
    with socket.socket() as reserva:
        reserva.bind(("127.0.0.1", 0))
        porta = reserva.getsockname()[1]
    processo = subprocess.Popen([binario, str(porta), str(estoque), str(vendas)], stdout=log, stderr=log)
    for _ in range(100):
        assert processo.poll() is None
        try:
            if chamar(porta, "GET", "/api/resumo")[0] == 200:
                return processo, porta
        except (subprocess.SubprocessError, ValueError):
            pass
        time.sleep(0.03)
    processo.terminate()
    processo.wait(timeout=5)
    raise AssertionError("API não ficou pronta")


def parar(processo):
    """Encerra API própria por SIGINT e exige saída limpa; sem retorno."""
    processo.send_signal(signal.SIGINT)
    assert processo.wait(timeout=5) == 0


def testar(binario):
    """Comprova append, recuperação e aviso sem desfazer pagamento; sem retorno."""
    with tempfile.TemporaryDirectory(prefix="bip-reinicio-") as pasta:
        raiz = pathlib.Path(pasta)
        estoque = raiz / "estoque.csv"
        vendas = raiz / "vendas.csv"  # Exercita argv[3], distinto do caminho derivado.
        movimentos = pathlib.Path(str(estoque) + ".movimentos.csv")
        estoque.write_text("codigo;nome;preco_centavos;quantidade;estoque_minimo\n7891000100103;Cafe;250;10;1\n")
        processo = None
        with (raiz / "servidor.log").open("wb") as log:
            try:
                processo, porta = iniciar(binario, estoque, vendas, log)
                assert chamar(porta, "POST", "/api/carrinho/itens", "codigo=7891000100103")[0] == 200
                assert chamar(porta, "POST", "/api/carrinho/pagamento", "forma=pix")[0] == 202
                assert chamar(porta, "POST", "/api/pagamento/simular", "resultado=aprovado")[0] == 201
                chamar(porta, "POST", "/api/carrinho/itens", "codigo=7891000100103")
                chamar(porta, "DELETE", "/api/carrinho/itens/7891000100103")
                chamar(porta, "POST", "/api/carrinho/itens", "codigo=7891000100103")
                chamar(porta, "DELETE", "/api/carrinho")
                parar(processo)
                processo, porta = iniciar(binario, estoque, vendas, log)
                _, historico = chamar(porta, "GET", "/api/vendas")
                assert historico["total"] == 1 and historico["vendas"][0]["id"] == 1
                _, eventos = chamar(porta, "GET", "/api/movimentacoes")
                assert [m["tipo"] for m in eventos["movimentacoes"]][:3] == ["cancelamento", "item_removido", "venda"]
                _, resumo = chamar(porta, "GET", "/api/resumo")
                assert resumo["gravacao_ok"] is True and resumo["faturamento_centavos"] == 250
                chamar(porta, "POST", "/api/carrinho/itens", "codigo=7891000100103")
                # Arquivos existentes também ficam somente leitura: append não depende
                # da permissão do diretório quando o arquivo já existe.
                vendas.chmod(0o444)
                movimentos.chmod(0o444)
                raiz.chmod(0o555)
                assert os.geteuid() != 0, "este teste de permissão exige usuário sem privilégios de root"
                status, pagamento = chamar(porta, "POST", "/api/carrinho/pagamento", "forma=dinheiro&recebido_centavos=500")
                assert status == 201 and pagamento["id"] == 2 and "Não foi possível salvar em disco" in pagamento["aviso"]
                _, resumo = chamar(porta, "GET", "/api/resumo")
                assert resumo["gravacao_ok"] is False and resumo["total_vendas"] == 2
                raiz.chmod(0o700)
                vendas.chmod(0o600)
                movimentos.chmod(0o600)
                status, produto = chamar(porta, "POST", "/api/produtos/7891000100103/entrada", "quantidade=1")
                assert status == 200 and "aviso" not in produto
                assert chamar(porta, "GET", "/api/resumo")[1]["gravacao_ok"] is True
                parar(processo)
                processo, porta = iniciar(binario, estoque, vendas, log)
                _, historico = chamar(porta, "GET", "/api/vendas")
                assert historico["total"] == 2 and [v["id"] for v in historico["vendas"]] == [2, 1]
                assert historico["vendas"][0]["troco_centavos"] == 250
                assert chamar(porta, "GET", "/api/produtos/7891000100103")[1]["quantidade"] == 9
                _, eventos = chamar(porta, "GET", "/api/movimentacoes")
                assert sum(m["tipo"] == "venda" for m in eventos["movimentacoes"]) == 2
                parar(processo)
                processo = None
            finally:
                raiz.chmod(0o700)
                for caminho in (vendas, movimentos):
                    if caminho.exists(): caminho.chmod(0o600)
                if processo is not None and processo.poll() is None:
                    processo.terminate()
                    processo.wait(timeout=5)
        assert "ERROR: AddressSanitizer" not in (raiz / "servidor.log").read_text()
        assert "runtime error:" not in (raiz / "servidor.log").read_text()
    print("Historico API: reinicio, eventos, permissao e recuperacao passaram.")


if __name__ == "__main__":
    testar(sys.argv[1])
