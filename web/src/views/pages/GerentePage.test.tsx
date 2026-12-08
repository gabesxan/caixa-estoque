import { render, screen, waitFor } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { MemoryRouter } from 'react-router-dom'
import { Theme } from '@radix-ui/themes'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import type { Produto } from '../../models/contrato'
import { GerentePage } from './GerentePage'

function respostaJson(dados: unknown, status = 200): Response {
  return new Response(JSON.stringify(dados), {
    status,
    headers: { 'Content-Type': 'application/json; charset=utf-8' },
  })
}

describe('views/GerentePage — cadastrar e filtrar produtos', () => {
  const fetchMock = vi.fn<typeof fetch>()

  beforeEach(() => {
    fetchMock.mockReset()
    vi.stubGlobal('fetch', fetchMock)
  })

  afterEach(() => {
    vi.unstubAllGlobals()
  })

  it('cadastra um produto pelo Dialog Radix e filtra por estoque baixo', async () => {
    let aviso: string | undefined
    const catalogo: Produto[] = [
      {
        codigo: '7891',
        nome: 'Água mineral 500ml',
        preco_centavos: 250,
        quantidade: 40,
        estoque_minimo: 10,
        estoque_baixo: false,
        custo_centavos: 0,
        margem_bp: null,
      },
      {
        codigo: '7893',
        nome: 'Pão de queijo 400g',
        preco_centavos: 1490,
        quantidade: 2,
        estoque_minimo: 5,
        estoque_baixo: true,
        custo_centavos: 0,
        margem_bp: null,
      },
    ]

    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'

      if (url === '/api/resumo') {
        return respostaJson({
          total_produtos: catalogo.length,
          produtos_estoque_baixo: catalogo.filter((p) => p.estoque_baixo).length,
          valor_estoque_centavos: 12980,
          total_vendas: 1,
          faturamento_centavos: 1500,
          aviso,
          gravacao_ok: !aviso,
          valor_estoque_custo_centavos: 0,
          produtos_sem_custo: 0,
        })
      }
      if (url.startsWith('/api/produtos') && metodo === 'GET') {
        const baixo = url.includes('baixo=1')
        const lista = baixo ? catalogo.filter((p) => p.estoque_baixo) : catalogo
        return respostaJson({ produtos: lista, total: lista.length })
      }
      if (url === '/api/produtos/7895/entrada' && metodo === 'POST') {
        expect(init?.body).toBe('quantidade=1&custo_centavos=320')
        aviso = 'Gravação pendente'
        return respostaJson({ ...catalogo[catalogo.length - 1], aviso })
      }
      if (url === '/api/produtos' && metodo === 'POST') {
        const params = new URLSearchParams(String(init?.body ?? ''))
        expect(params.get('custo_centavos')).toBe('250')
        const novo: Produto = {
          codigo: params.get('codigo') ?? '',
          nome: params.get('nome') ?? '',
          preco_centavos: Number(params.get('preco_centavos') ?? 0),
          quantidade: Number(params.get('quantidade') ?? 0),
          estoque_minimo: Number(params.get('estoque_minimo') ?? 0),
          estoque_baixo:
            Number(params.get('quantidade') ?? 0) <=
            Number(params.get('estoque_minimo') ?? 0),
          custo_centavos: 0,
          margem_bp: null,
        }
        catalogo.push(novo)
        return respostaJson(novo, 201)
      }
      if (url === '/api/movimentacoes') {
        return respostaJson({ movimentacoes: [] })
      }
      if (url === '/api/vendas') {
        return respostaJson({ vendas: [], total: 0 })
      }
      return respostaJson({}, 404)
    })

    const user = userEvent.setup()
    render(
      <Theme>
        <MemoryRouter>
          <GerentePage />
        </MemoryRouter>
      </Theme>,
    )

    // Abre a aba Produtos
    await user.click(screen.getByRole('tab', { name: /Produtos/i }))
    expect(await screen.findByText('Água mineral 500ml')).toBeInTheDocument()

    // Cadastra novo produto pelo Dialog
    await user.click(screen.getByRole('button', { name: /Novo produto/i }))
    await user.type(screen.getByLabelText(/Código de barras/i), '7895')
    await user.type(screen.getByLabelText(/Nome do produto/i), 'Suco de uva 1L')
    await user.type(screen.getByLabelText(/Custo unitário/i), '2,50')
    await user.type(screen.getByLabelText(/Preço/i), '8,50')
    await user.clear(screen.getByLabelText(/Quantidade inicial/i))
    await user.type(screen.getByLabelText(/Quantidade inicial/i), '12')
    await user.click(screen.getByRole('button', { name: /^Cadastrar$/i }))

    expect(await screen.findByText('Suco de uva 1L')).toBeInTheDocument()

    await user.click(
      screen.getByRole('button', { name: 'Entrada de estoque para Suco de uva 1L' }),
    )
    await user.type(screen.getByLabelText(/Custo desta entrada/), '3,20')
    await user.click(screen.getByRole('button', { name: 'Confirmar entrada' }))
    expect(await screen.findByText(/Alteração feita na memória/)).toBeInTheDocument()
    await user.click(screen.getByRole('button', { name: 'Dispensar aviso de gravação' }))
    expect(screen.queryByText(/Alteração feita na memória/)).not.toBeInTheDocument()

    // Filtra apenas estoque baixo (baixo=1)
    await user.click(screen.getByRole('button', { name: /Só estoque baixo/i }))
    await waitFor(() => {
      expect(screen.queryByText('Água mineral 500ml')).not.toBeInTheDocument()
      expect(screen.getByText('Pão de queijo 400g')).toBeInTheDocument()
    })
  })
})
