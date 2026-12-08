"""test_arranque.py — configuração por ambiente, CSV ausente e SIGTERM."""
import json
import os
import pathlib
import signal
import socket
import subprocess
import sys
import tempfile
import time


def testar(binario):
    """Inicia processo isolado e sempre o encerra; devolve nada se tudo passar."""
    for argumentos in (["abc"], ["0"], ["65536"], ["8080", "x", "extra", "a-mais"]):
        resultado = subprocess.run([binario, *argumentos], capture_output=True, timeout=5)
        assert resultado.returncode != 0 and b"uso:" in resultado.stderr
    with tempfile.TemporaryDirectory(prefix="caixa-arranque-") as pasta:
        raiz = pathlib.Path(pasta)
        (raiz / "data").mkdir()
        with socket.socket() as reserva:
            reserva.bind(("127.0.0.1", 0))
            porta = reserva.getsockname()[1]
        ambiente = dict(os.environ, PORTA=str(porta))
        with (raiz / "servidor.log").open("wb") as log:
            processo = subprocess.Popen([binario], cwd=pasta, env=ambiente, stdout=log, stderr=log)
            try:
                for _ in range(100):
                    assert processo.poll() is None, "servidor encerrou antes de escutar"
                    try:
                        resultado = subprocess.run(["curl", "-fsS", "--max-time", "1",
                            f"http://127.0.0.1:{porta}/api/produtos"], capture_output=True, timeout=2)
                        if resultado.returncode == 0:
                            assert json.loads(resultado.stdout) == {"produtos": [], "total": 0}
                            break
                    except subprocess.TimeoutExpired:
                        pass
                    time.sleep(0.05)
                else:
                    raise AssertionError("porta de PORTA não ficou disponível")
                processo.send_signal(signal.SIGTERM)
                assert processo.wait(timeout=5) == 0
            finally:
                if processo.poll() is None:
                    processo.terminate()
                    processo.wait(timeout=5)
        assert "estoque vazio" in (raiz / "servidor.log").read_text()
        assert (raiz / "data/produtos.csv").read_text().startswith("codigo;nome;")
    print("Arranque: PORTA, argumentos invalidos, CSV ausente e SIGTERM passaram.")


if __name__ == "__main__":
    testar(sys.argv[1])
