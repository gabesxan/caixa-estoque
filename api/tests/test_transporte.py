"""test_transporte.py — limites TCP reais e encerramento com conexão aberta."""
import json
import os
import signal
import socket
import sys
import time


def trocar(porta, partes):
    """Envia partes de um pedido e devolve status/corpo, fechando o socket."""
    with socket.create_connection(("127.0.0.1", porta), timeout=6) as cliente:
        for parte in partes:
            cliente.sendall(parte)
            time.sleep(0.01)
        resposta = b""
        while True:
            try:
                trecho = cliente.recv(65536)
            except ConnectionResetError:
                break  # Um pedido grande pode deixar bytes recusados no socket.
            if not trecho:
                break
            resposta += trecho
    cabecalhos, corpo = resposta.split(b"\r\n\r\n", 1)
    return int(cabecalhos.split()[1]), json.loads(corpo)


def testar(porta, pid):
    """Confere protocolo e sinaliza somente o servidor cujo pid o teste criou."""
    status, corpo = trocar(porta, [b"GET /api/", b"resumo HTTP/1.1\r\nHost: localhost\r\n", b"\r\n"])
    assert status == 200 and corpo["total_vendas"] == 4
    pedidos = [
        (b"GET / HTTP/9\r\n\r\n", 400),
        (b"POST /api/produtos HTTP/1.1\r\nContent-Length: 99999\r\n\r\n", 413),
        (b"GET / HTTP/1.1\r\nX: " + b"A" * 8192 + b"\r\n\r\n", 413),
        (b"POST / HTTP/1.1\r\nContent-Length: 0\r\nContent-Length: 0\r\n\r\n", 400),
        (b"POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n", 400),
        (b"POST / HTTP/1.1\r\nContent-Length: 3\r\nContent-Type: text/plain\r\n\r\nx=1", 400),
        (b"GET / HTTP/1.1\r\nX: a\nb\r\n\r\n", 400),
    ]
    for pedido, esperado in pedidos:
        status, corpo = trocar(porta, [pedido])
        assert status == esperado and corpo["codigo"] == "INVALIDO", (status, esperado)
    pedido = [b"POST /api/carrinho/itens HTTP/1.1\r\nContent-Length: 10\r\n",
              b"Content-Type: application/x-www-form-urlencoded\r\n\r\n", b"codigo=", b"QA1"]
    status, corpo = trocar(porta, pedido)
    assert status == 200 and corpo["total_unidades"] == 1
    # Fica incompleto: SO_RCVTIMEO deve devolver 400 sem bloquear o totem para sempre.
    status, corpo = trocar(porta, [b"GET /api/resumo HTTP/1.1\r\n"])
    assert status == 400
    with socket.create_connection(("127.0.0.1", porta), timeout=3) as cliente:
        cliente.sendall(b"GET /api/resumo HTTP/1.1\r\n")
        time.sleep(0.05)
        inicio = time.monotonic()
        os.kill(pid, signal.SIGINT)
        assert cliente.recv(1) == b""
        assert time.monotonic() - inicio < 2
    print("Transporte: fragmentacao, limites, timeout e SIGINT passaram.")


if __name__ == "__main__":
    testar(int(sys.argv[1]), int(sys.argv[2]))
