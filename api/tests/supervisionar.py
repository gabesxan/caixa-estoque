"""supervisionar.py — teto global do teste, incluindo limpeza e processos filhos."""
import os
import signal
import subprocess
import sys
import time


class Interrupcao(Exception):
    """Carrega o número do sinal para encerrar os descendentes fora do handler."""


def interromper(sinal, quadro):
    """Transforma SIGINT/SIGTERM em saída pelo finally; recebe sinal/quadro."""
    del quadro
    raise Interrupcao(sinal)


def grupo_vivo(grupo):
    """Consulta estados reais do grupo; devolve True somente para membros vivos."""
    estados = subprocess.run(["ps", "-axo", "pgid=,state="], check=True,
                             capture_output=True, text=True).stdout.splitlines()
    return any(len(linha.split()) == 2 and linha.split()[0] == str(grupo) and
               not linha.split()[1].startswith("Z") for linha in estados)


def sinalizar(grupo, sinal):
    """Envia sinal; só ignora grupo inexistente ou recusa após todos já terminarem."""
    try:
        os.killpg(grupo, sinal)
    except ProcessLookupError:
        pass
    except PermissionError:
        # Pode terminar entre ps e killpg. Nunca ignoramos recusa a membro vivo.
        if grupo_vivo(grupo):
            raise


def encerrar_grupo(processo):
    """Encerra somente o grupo criado pelo supervisor, escalando após curto prazo."""
    grupo = processo.pid
    sinalizar(grupo, signal.SIGTERM)
    time.sleep(0.3)
    processo.poll()  # Recolhe o filho já encerrado antes de sinalizar novamente.
    # macOS pode devolver EPERM para grupos só com zombies; não há execução
    # para encerrar nesse caso. Uma recusa de sinal a processo vivo não é ignorada.
    if grupo_vivo(grupo):
        sinalizar(grupo, signal.SIGKILL)


def executar(argumentos):
    """Recebe segundos/comando; retorna status real ou 124 se ultrapassar o teto."""
    try:
        limite = int(argumentos[0])
        if not 1 <= limite <= 300 or len(argumentos) < 2:
            raise ValueError
    except (ValueError, IndexError):
        print("uso: supervisionar.py <segundos de 1 a 300> <comando...>", file=sys.stderr)
        return 2
    ambiente = dict(os.environ, CAIXA_TESTE_SUPERVISIONADO="1")
    processo = None
    signal.signal(signal.SIGINT, interromper)
    signal.signal(signal.SIGTERM, interromper)
    try:
        processo = subprocess.Popen(argumentos[1:], env=ambiente, stdin=subprocess.DEVNULL,
                                    start_new_session=True)
        return processo.wait(timeout=limite)
    except subprocess.TimeoutExpired:
        print(f"teste da API excedeu o teto global de {limite}s", file=sys.stderr, flush=True)
        return 124
    except Interrupcao as erro:
        return 128 + erro.args[0]
    finally:
        # O grupo tem apenas descendentes desta execução, inclusive curl e API.
        # Também remove órfãos se o script falhar antes de guardar seus pids.
        signal.signal(signal.SIGINT, signal.SIG_IGN)
        signal.signal(signal.SIGTERM, signal.SIG_IGN)
        if processo is not None:
            encerrar_grupo(processo)
            processo.wait()


if __name__ == "__main__":
    sys.exit(executar(sys.argv[1:]))
