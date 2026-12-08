import { act, renderHook, waitFor } from '@testing-library/react'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import type { Produto, ResumoEstoque } from '../models/contrato'
import { useEstoque } from './useEstoque'

function respostaJson(dados: unknown, status = 200): Response {
  return new Response(JSON.stringify(dados), {
    status,
    headers: { 'Content-Type': 'application/json; charset=utf-8' },
  })
}

const PRODUTO_AGUA: Produto = {
  codigo: '7891',
  nome: 'Água mineral 500ml',
  preco_centavos: 250,
  quantidade: 40,
  estoque_minimo: 10,
  estoque_baixo: false,
  custo_centavos: 0,
  margem_bp: null,
}

const PRODUTO_PAO: Produto = {
  codigo: '7893',
  nome: 'Pão de queijo 400g',
  preco_centavos: 1490,
  quantidade: 2,
  estoque_minimo: 5,
  estoque_baixo: true,
  custo_centavos: 0,
  margem_bp: null,
}

const RESUMO: ResumoEstoque = {
  total_produtos: 2,
  produtos_estoque_baixo: 1,
  valor_estoque_centavos: 12980,
  total_vendas: 3,
  faturamento_centavos: 4500,
  gravacao_ok: true,
  valor_estoque_custo_centavos: 0,
  produtos_sem_custo: 0,
}

describe('controllers/useEstoque', () => {
  const fetchMock = vi.fn<typeof fetch>()

  beforeEach(() => {
    fetchMock.mockReset()
    vi.stubGlobal('fetch', fetchMock)
  })

  afterEach(() => {
    vi.unstubAllGlobals()
  })

  it('carrega resumo/produtos/movimentações/vendas, cadastra produto e trata EM_USO na remoção', async () => {
    const catalogo = [PRODUTO_AGUA, PRODUTO_PAO]

    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'

      if (url === '/api/resumo' && metodo === 'GET') {
        return respostaJson(RESUMO)
      }
      if (url.startsWith('/api/produtos') && metodo === 'GET') {
        const baixo = url.includes('baixo=1')
        const lista = baixo ? catalogo.filter((p) => p.estoque_baixo) : catalogo
        return respostaJson({ produtos: lista, total: lista.length })
      }
      if (url === '/api/produtos' && metodo === 'POST') {
        const novo: Produto = {
          codigo: '7899',
          nome: 'Biscoito',
          preco_centavos: 399,
          quantidade: 15,
          estoque_minimo: 5,
          estoque_baixo: false,
          custo_centavos: 0,
          margem_bp: null,
        }
        catalogo.push(novo)
        return respostaJson(novo, 201)
      }
      if (url === '/api/produtos/7891' && metodo === 'DELETE') {
        return respostaJson({ erro: 'Produto no carrinho', codigo: 'EM_USO' }, 409)
      }
      if (url === '/api/movimentacoes') {
        return respostaJson({ movimentacoes: [] })
      }
      if (url === '/api/vendas') {
        return respostaJson({ vendas: [], total: 0 })
      }
      return respostaJson({ erro: 'Não encontrado', codigo: 'ROTA_INEXISTENTE' }, 404)
    })

    const { result } = renderHook(() => useEstoque())
    await waitFor(() => expect(result.current.carregando).toBe(false))
    expect(result.current.resumo.total_produtos).toBe(2)
    expect(result.current.produtos).toHaveLength(2)

    // Cadastra novo produto
    await act(async () => {
      const res = await result.current.cadastrarProduto({
        codigo: '7899',
        nome: 'Biscoito',
        preco_centavos: 399,
        quantidade: 15,
        estoque_minimo: 5,
      })
      expect(res.ok).toBe(true)
    })
    expect(result.current.produtos).toHaveLength(3)

    // Tenta remover item em uso no carrinho (409 EM_USO)
    await act(async () => {
      const res = await result.current.excluirProduto('7891')
      expect(res.ok).toBe(false)
      expect(res.erro).toBe('Esse produto está num carrinho aberto')
    })
  })

  it('envia motivo na saída e confirma inventário tratando 409 PAGAMENTO_PENDENTE', async () => {
    const catalogo = [PRODUTO_AGUA, PRODUTO_PAO]
    let pagamentoPendente = false

    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'
      if (url === '/api/resumo') return respostaJson(RESUMO)
      if (url.startsWith('/api/produtos') && metodo === 'GET') {
        return respostaJson({ produtos: catalogo, total: catalogo.length })
      }
      if (url === '/api/produtos/7891/saida' && metodo === 'POST') {
        expect(init?.body).toBe('quantidade=2&motivo=avaria&observacao=Lacre+rompido')
        return respostaJson({ ...PRODUTO_AGUA, quantidade: 38 })
      }
      if (url === '/api/inventario' && metodo === 'POST') {
        if (pagamentoPendente) {
          return respostaJson(
            { erro: 'Tem um pagamento em andamento', codigo: 'PAGAMENTO_PENDENTE' },
            409,
          )
        }
        expect(init?.body).toBe(
          'contagens=7891%3A42&motivo=erro_contagem&observacao=Confer%C3%AAncia',
        )
        return respostaJson({
          inventario: {
            conferidos: 1,
            ajustados: 1,
            motivo: 'erro_contagem',
            observacao: 'Conferência',
            itens: [
              {
                codigo: '7891',
                nome: PRODUTO_AGUA.nome,
                saldo_anterior: 40,
                contagem: 42,
                diferenca: 2,
              },
            ],
          },
        })
      }
      if (url === '/api/movimentacoes') return respostaJson({ movimentacoes: [] })
      if (url === '/api/vendas') return respostaJson({ vendas: [], total: 0 })
      return respostaJson({}, 404)
    })

    const { result } = renderHook(() => useEstoque())
    await waitFor(() => expect(result.current.carregando).toBe(false))

    await act(async () => {
      const resSaida = await result.current.darSaida('7891', 2, 'avaria', 'Lacre rompido')
      expect(resSaida.ok).toBe(true)
    })

    await act(async () => {
      const resInv = await result.current.confirmarInventario({
        itens: [{ codigo: '7891', contagem: 42 }],
        motivo: 'erro_contagem',
        observacao: 'Conferência',
      })
      expect(resInv.ok).toBe(true)
      expect(resInv.inventario?.ajustados).toBe(1)
    })

    pagamentoPendente = true
    await act(async () => {
      const resBloq = await result.current.confirmarInventario({
        itens: [{ codigo: '7891', contagem: 41 }],
        motivo: 'avaria',
      })
      expect(resBloq.ok).toBe(false)
      expect(resBloq.erro).toContain('pagamento em andamento')
    })
  })
})
