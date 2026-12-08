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

  it('cadastra item +18, exige motivo na saída, confirma inventário parcial e exibe histórico completo', async () => {
    const catalogo: Produto[] = [
      {
        codigo: '7894900011517',
        nome: 'Coca-Cola 2L',
        preco_centavos: 1049,
        quantidade: 24,
        estoque_minimo: 6,
        estoque_baixo: false,
        custo_centavos: 703,
        margem_bp: 3298,
      },
      {
        codigo: '7891000325858',
        nome: 'Leite em Pó Ninho 380g',
        preco_centavos: 1790,
        quantidade: 12,
        estoque_minimo: 4,
        estoque_baixo: false,
        custo_centavos: 1217,
        margem_bp: 3201,
      },
      {
        codigo: '7896089011982',
        nome: 'Café Pilão 250g',
        preco_centavos: 1299,
        quantidade: 19,
        estoque_minimo: 5,
        estoque_baixo: false,
        custo_centavos: 805,
        margem_bp: 3802,
      },
    ]
    const movimentacoes: Array<{
      tipo: string
      codigo: string
      nome: string
      quantidade: number
      data: number
      motivo?: string | null
      observacao?: string | null
      saldo_anterior?: number | null
      saldo_novo?: number | null
    }> = []

    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'
      const body = String(init?.body ?? '')
      const params = new URLSearchParams(body)

      if (url === '/api/resumo') {
        return respostaJson({
          total_produtos: catalogo.length,
          produtos_estoque_baixo: 0,
          valor_estoque_centavos: 50000,
          valor_estoque_custo_centavos: 30000,
          produtos_sem_custo: 0,
          total_vendas: 0,
          faturamento_centavos: 0,
          gravacao_ok: true,
        })
      }
      if (url.startsWith('/api/produtos') && metodo === 'GET') {
        return respostaJson({ produtos: catalogo, total: catalogo.length })
      }
      if (url === '/api/produtos' && metodo === 'POST') {
        expect(params.get('restrito_idade')).toBe('1')
        const novo: Produto = {
          codigo: params.get('codigo') ?? '',
          nome: params.get('nome') ?? '',
          preco_centavos: Number(params.get('preco_centavos') ?? 0),
          quantidade: Number(params.get('quantidade') ?? 0),
          estoque_minimo: Number(params.get('estoque_minimo') ?? 0),
          estoque_baixo: false,
          custo_centavos: 0,
          margem_bp: null,
          restrito_idade: true,
        }
        catalogo.push(novo)
        return respostaJson(novo, 201)
      }
      if (url === '/api/produtos/7894900011517/saida' && metodo === 'POST') {
        expect(params.get('motivo')).toBe('avaria')
        expect(params.get('observacao')).toBe('Garrafa amassada')
        catalogo[0] = { ...catalogo[0], quantidade: 22 }
        movimentacoes.unshift({
          tipo: 'saida',
          codigo: '7894900011517',
          nome: 'Coca-Cola 2L',
          quantidade: 2,
          data: 1765130100,
          motivo: 'avaria',
          observacao: 'Garrafa amassada',
          saldo_anterior: null,
          saldo_novo: null,
        })
        return respostaJson(catalogo[0])
      }
      if (url === '/api/inventario' && metodo === 'POST') {
        expect(params.get('contagens')).toBe(
          '7894900011517:28,7891000325858:12,7896089011982:17',
        )
        expect(params.get('motivo')).toBe('erro_contagem')
        catalogo[0] = { ...catalogo[0], quantidade: 28 }
        catalogo[2] = { ...catalogo[2], quantidade: 17 }
        movimentacoes.unshift({
          tipo: 'inventario',
          codigo: '7894900011517',
          nome: 'Coca-Cola 2L',
          quantidade: 6,
          data: 1765130200,
          motivo: 'erro_contagem',
          observacao: 'Conferência geral',
          saldo_anterior: 22,
          saldo_novo: 28,
        })
        return respostaJson({
          inventario: {
            conferidos: 3,
            ajustados: 2,
            motivo: 'erro_contagem',
            observacao: 'Conferência geral',
            itens: [
              {
                codigo: '7894900011517',
                nome: 'Coca-Cola 2L',
                saldo_anterior: 22,
                contagem: 28,
                diferenca: 6,
              },
              {
                codigo: '7891000325858',
                nome: 'Leite em Pó Ninho 380g',
                saldo_anterior: 12,
                contagem: 12,
                diferenca: 0,
              },
              {
                codigo: '7896089011982',
                nome: 'Café Pilão 250g',
                saldo_anterior: 19,
                contagem: 17,
                diferenca: -2,
              },
            ],
          },
        })
      }
      if (url === '/api/movimentacoes') {
        return respostaJson({ movimentacoes })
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

    // 1. Cadastro +18 e selo na tabela de Produtos
    await user.click(screen.getByRole('tab', { name: /Produtos/i }))
    await user.click(screen.getByRole('button', { name: /Novo produto/i }))
    await user.type(screen.getByLabelText(/Código de barras/i), '7896045523412')
    await user.type(screen.getByLabelText(/Nome do produto/i), 'Heineken 350ml')
    await user.type(screen.getByLabelText(/Preço/i), '5,99')
    await user.clear(screen.getByLabelText(/Quantidade inicial/i))
    await user.type(screen.getByLabelText(/Quantidade inicial/i), '24')
    await user.click(screen.getByLabelText(/Produto \+18/i))
    await user.click(screen.getByRole('button', { name: /^Cadastrar$/i }))
    expect(await screen.findByText('Heineken 350ml')).toBeInTheDocument()
    expect(screen.getByText('+18')).toBeInTheDocument()

    // 2. Saída bloqueada sem motivo, habilitada com motivo
    await user.click(
      screen.getByRole('button', { name: 'Saída de estoque para Coca-Cola 2L' }),
    )
    const btnRegistrarSaida = screen.getByRole('button', { name: 'Registrar saída' })
    expect(btnRegistrarSaida).toBeDisabled()
    await user.clear(screen.getByLabelText('Quantidade'))
    await user.type(screen.getByLabelText('Quantidade'), '2')
    await user.selectOptions(screen.getByLabelText('Motivo da saída'), 'avaria')
    await user.type(screen.getByLabelText('Observação'), 'Garrafa amassada')
    expect(btnRegistrarSaida).toBeEnabled()
    await user.click(btnRegistrarSaida)
    expect(await screen.findByText(/Saída de -2/)).toBeInTheDocument()

    // 3. Aba Inventário: diferenças ao vivo, envio parcial e card fixo
    await user.click(screen.getByRole('tab', { name: /Inventário/i }))
    await user.type(screen.getByLabelText('Contagem física de Coca-Cola 2L'), '28')
    await user.type(
      screen.getByLabelText('Contagem física de Leite em Pó Ninho 380g'),
      '12',
    )
    await user.type(screen.getByLabelText('Contagem física de Café Pilão 250g'), '17')

    expect(screen.getByText('Sobra (+6)')).toBeInTheDocument()
    expect(screen.getByText('Bateu')).toBeInTheDocument()
    expect(screen.getByText('Diferença (-2)')).toBeInTheDocument()

    const btnConfirmarInv = screen.getByRole('button', { name: /Confirmar inventário/i })
    expect(btnConfirmarInv).toBeDisabled()
    await user.selectOptions(screen.getByLabelText('Motivo do ajuste'), 'erro_contagem')
    await user.type(screen.getByLabelText('Observação'), 'Conferência geral')
    expect(btnConfirmarInv).toBeEnabled()
    await user.click(btnConfirmarInv)

    expect(
      await screen.findByText(/Inventário registrado! · 3 conferidos · 2 ajustados/),
    ).toBeInTheDocument()
    expect(screen.getByText(/de 22 para 28 · Erro de contagem/)).toBeInTheDocument()

    await user.click(screen.getByRole('button', { name: /Nova conferência/i }))
    expect(screen.getByLabelText('Contagem física de Coca-Cola 2L')).toHaveValue('')

    // 4. Aba Movimentações exibe inventário + saída com motivo e observação
    await user.click(screen.getByRole('tab', { name: /Movimentações/i }))
    expect(await screen.findByText('Inventário · Erro de contagem')).toBeInTheDocument()
    expect(screen.getByText('de 22 para 28')).toBeInTheDocument()
    expect(screen.getByText('Saída · Avaria')).toBeInTheDocument()
    expect(screen.getByText('Garrafa amassada')).toBeInTheDocument()
  })
})
