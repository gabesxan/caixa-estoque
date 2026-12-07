"""test_supervisao.py — regressão: curl travado, stdin fechado e stdout em pipe."""
import os
import pathlib
import subprocess
import sys
import tempfile
import time


def conferir_encerramento(arquivo):
    """Confere que o curl e seu grupo não têm processos executando; sem retorno."""
    pid, grupo = arquivo.read_text().split()
    estado = subprocess.run(["ps", "-p", pid, "-o", "state="], capture_output=True, text=True)
    assert not estado.stdout.strip() or estado.stdout.strip().startswith("Z"), estado.stdout
    tabela = subprocess.run(["ps", "-axo", "pgid=,state="], capture_output=True, text=True, check=True).stdout
    vivos = [linha for linha in tabela.splitlines() if len(linha.split()) == 2 and
             linha.split()[0] == grupo and not linha.split()[1].startswith("Z")]
    assert not vivos, vivos


def testar():
    """Provoca comando travado e exige saída 124 sem processos vivos; sem retorno."""
    with tempfile.TemporaryDirectory(prefix="caixa-supervisao-") as pasta:
        raiz = pathlib.Path(pasta)
        pid = raiz / "curl.pid"
        # Este curl falso ignora --max-time para comprovar o teto do script inteiro.
        falso = raiz / "curl"
        falso.write_text(f'#!{sys.executable}\nimport os, pathlib, time\n'
                         f'pathlib.Path({str(pid)!r}).write_text(f"{{os.getpid()}} {{os.getpgrp()}}")\n'
                         'time.sleep(30)\n')
        falso.chmod(0o755)
        ambiente = dict(os.environ, PATH=pasta + ":" + os.environ["PATH"], TEMPO_LIMITE_TESTE_API="5")
        ambiente.pop("CAIXA_TESTE_SUPERVISIONADO", None)
        inicio = time.monotonic()
        resultado = subprocess.run(["bash", "tests/test_api.sh"], env=ambiente,
                                   stdin=subprocess.DEVNULL, capture_output=True, timeout=12)
        assert resultado.returncode == 124, resultado.stderr.decode()
        assert b"teto global de 5s" in resultado.stderr
        assert time.monotonic() - inicio < 10
        assert pid.exists(), "o teste não chegou ao curl simulado"
        conferir_encerramento(pid)
        pid.unlink()
        ambiente["TEMPO_LIMITE_TESTE_API"] = "60"
        processo = subprocess.Popen(["bash", "tests/test_api.sh"], env=ambiente,
                                    stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            for _ in range(100):
                if pid.exists(): break
                assert processo.poll() is None
                time.sleep(0.05)
            assert pid.exists(), "curl não iniciou para o cenário SIGTERM"
            processo.terminate()
            processo.communicate(timeout=5)
            assert processo.returncode == 143
            conferir_encerramento(pid)
        finally:
            if processo.poll() is None:
                processo.terminate()
                processo.communicate(timeout=5)
    print("Supervisao: timeout global, SIGTERM, stdin fechado e limpeza do grupo passaram.")


if __name__ == "__main__":
    testar()
