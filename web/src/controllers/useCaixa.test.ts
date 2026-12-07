import { act, renderHook, waitFor } from '@testing-library/react'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import type { Carrinho, Venda } from '../models/contrato'
import { useCaixa } from './useCaixa'

function respostaJson(dados: unknown, status = 200): Response {
  return new Response(JSON.stringify(dados), {
    status,
    headers: { 'Content-Type': 'application/json; charset=utf-8' },
  })
}

const CARRINHO_VAZIO: Carrinho = { itens: [], total_centavos: 0, total_unidades: 0 }

const CARRINHO_COM_AGUA: Carrinho = {
  itens: [
    {
      codigo: '7891000100103',
      nome: 'Água mineral 500ml',
      preco_centavos: 250,
      quantidade: 1,
      subtotal_centavos: 250,
      disponivel: 40,
    },
  ],
  total_centavos: 250,
  total_unidades: 1,
}

const VENDA_EXEMPLO: Venda = {
  id: 1,
  data: 1765130000,
  forma: 'dinheiro',
  itens: [
    {
      codigo: '7891000100103',
      nome: 'Água mineral 500ml',
      preco_centavos: 250,
      quantidade: 1,
    },
  ],
  total_centavos: 250,
  recebido_centavos: 1000,
  troco_centavos: 750,
  troco_detalhado: [
    { valor_centavos: 500, quantidade: 1 },
    { valor_centavos: 200, quantidade: 1 },
    { valor_centavos: 50, quantidade: 1 },
  ],
}

describe('controllers/useCaixa', () => {
  const fetchMock = vi.fn<typeof fetch>()

  beforeEach(() => {
    fetchMock.mockReset()
    vi.stubGlobal('fetch', fetchMock)
  })

  afterEach(() => {
    vi.unstubAllGlobals()
  })

  it('bipa item enviando x-www-form-urlencoded e atualiza o carrinho', async () => {
    fetchMock
      .mockResolvedValueOnce(respostaJson(CARRINHO_VAZIO)) // GET /api/carrinho inicial
      .mockResolvedValueOnce(respostaJson(CARRINHO_COM_AGUA)) // POST /api/carrinho/itens

    const { result } = renderHook(() => useCaixa())
    await waitFor(() => expect(fetchMock).toHaveBeenCalledTimes(1))

    act(() => {
      result.current.iniciarCompra()
      result.current.alterarCodigo('7891000100103')
    })

    let ok = false
    await act(async () => {
      ok = await result.current.biparCodigo()
    })

    expect(ok).toBe(true)
    expect(result.current.carrinho.total_centavos).toBe(250)
    expect(result.current.ultimoBip?.codigo).toBe('7891000100103')

    const [url, init] = fetchMock.mock.calls[1]
    expect(url).toBe('/api/carrinho/itens')
    expect(init?.method).toBe('POST')
    expect(init?.body).toBe('codigo=7891000100103&quantidade=1')
  })

  it('exibe os textos do CMO para NAO_ENCONTRADO e SEM_ESTOQUE', async () => {
    fetchMock
      .mockResolvedValueOnce(respostaJson(CARRINHO_VAZIO))
      .mockResolvedValueOnce(
        respostaJson({ erro: 'Produto não existe', codigo: 'NAO_ENCONTRADO' }, 404),
      )
      .mockResolvedValueOnce(
        respostaJson({ erro: 'Sem unidades', codigo: 'SEM_ESTOQUE' }, 409),
      )

    const { result } = renderHook(() => useCaixa())
    await waitFor(() => expect(fetchMock).toHaveBeenCalledTimes(1))

    await act(async () => {
      await result.current.biparCodigo('9999')
    })
    expect(result.current.erro?.mensagem).toBe('Ops, código não encontrado')

    await act(async () => {
      await result.current.biparCodigo('7891000100103')
    })
    expect(result.current.erro?.mensagem).toBe('Esgotado na prateleira')
  })

  it('finaliza pagamento em dinheiro e cancela compra corretamente', async () => {
    fetchMock
      .mockResolvedValueOnce(respostaJson(CARRINHO_COM_AGUA)) // já abre passando
      .mockResolvedValueOnce(respostaJson(VENDA_EXEMPLO, 201)) // POST pagamento
      .mockResolvedValueOnce(respostaJson(CARRINHO_VAZIO)) // DELETE cancelar

    const { result } = renderHook(() => useCaixa())
    await waitFor(() => expect(result.current.etapa).toBe('passando'))

    act(() => result.current.irParaPagamento())
    expect(result.current.etapa).toBe('pagamento')

    await act(async () => {
      await result.current.confirmarPagamento('dinheiro', 1000)
    })

    expect(result.current.etapa).toBe('recibo')
    expect(result.current.vendaConcluida?.troco_centavos).toBe(750)
    expect(result.current.carrinho.itens).toHaveLength(0)

    await act(async () => {
      await result.current.cancelarCompra()
    })
    expect(result.current.etapa).toBe('inicio')
  })
})
