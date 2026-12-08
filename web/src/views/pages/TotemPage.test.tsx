import { render, screen, waitFor } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { MemoryRouter } from 'react-router-dom'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { MotionConfig } from 'motion/react'
import type { Carrinho, Venda } from '../../models/contrato'
import { TotemPage } from './TotemPage'

function respostaJson(dados: unknown, status = 200): Response {
  return new Response(JSON.stringify(dados), {
    status,
    headers: { 'Content-Type': 'application/json; charset=utf-8' },
  })
}

const CARRINHO_VAZIO: Carrinho = { itens: [], total_centavos: 0, total_unidades: 0 }

const CARRINHO_CAFE: Carrinho = {
  itens: [
    {
      codigo: '7892',
      nome: 'Café torrado 250g',
      preco_centavos: 1250,
      quantidade: 1,
      subtotal_centavos: 1250,
      disponivel: 12,
    },
  ],
  total_centavos: 1250,
  total_unidades: 1,
}

const VENDA_CAFE: Venda = {
  id: 7,
  data: 1765130000,
  forma: 'dinheiro',
  itens: [
    {
      codigo: '7892',
      nome: 'Café torrado 250g',
      preco_centavos: 1250,
      quantidade: 1,
    },
  ],
  total_centavos: 1250,
  recebido_centavos: 2000,
  troco_centavos: 750,
  troco_detalhado: [
    { valor_centavos: 500, quantidade: 1 },
    { valor_centavos: 200, quantidade: 1 },
    { valor_centavos: 50, quantidade: 1 },
  ],
}

describe('views/TotemPage — fluxo completo do caixa', () => {
  const fetchMock = vi.fn<typeof fetch>()

  beforeEach(() => {
    fetchMock.mockReset()
    vi.stubGlobal('fetch', fetchMock)
  })

  afterEach(() => {
    vi.unstubAllGlobals()
  })

  it('percorre início → bipar produto → pagar em dinheiro → recibo com troco → nova compra', async () => {
    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'

      if (url === '/api/carrinho' && metodo === 'GET') {
        return respostaJson(CARRINHO_VAZIO)
      }
      if (url.startsWith('/api/produtos')) {
        return respostaJson({ produtos: [], total: 0 })
      }
      if (url === '/api/carrinho/itens' && metodo === 'POST') {
        return respostaJson(CARRINHO_CAFE)
      }
      if (url === '/api/carrinho/pagamento' && metodo === 'POST') {
        return respostaJson(VENDA_CAFE, 201)
      }
      return respostaJson({ erro: 'Não encontrado', codigo: 'ROTA_INEXISTENTE' }, 404)
    })

    const user = userEvent.setup()
    render(
      <MotionConfig reducedMotion="always">
        <MemoryRouter>
          <TotemPage />
        </MemoryRouter>
      </MotionConfig>,
    )

    // 1. Tela inicial
    expect(screen.getByText('Bora passar as compras?')).toBeInTheDocument()
    await user.click(screen.getByRole('button', { name: /Começar compras/i }))

    // 2. Bipa produto pelo campo
    const campo = screen.getByLabelText(/Bipa ou digita o código/i)
    await user.type(campo, '7892')
    await user.click(screen.getByRole('button', { name: /^Bipar$/i }))

    expect(await screen.findByText('Café torrado 250g')).toBeInTheDocument()
    expect(screen.getByTestId('total-carrinho')).toHaveTextContent('R$ 12,50')

    // 3. Vai para pagamento em dinheiro
    await user.click(screen.getByRole('button', { name: /^Pagar$/i }))
    const campoRecebido = screen.getByLabelText(/Valor recebido/i)
    await user.type(campoRecebido, '20,00')
    await user.click(screen.getByRole('button', { name: /Confirmar pagamento/i }))

    // 4. Recibo e troco detalhado
    expect(await screen.findByText('Troco certinho na mão')).toBeInTheDocument()
    expect(screen.getByText('Nota R$ 5,00')).toBeInTheDocument()
    expect(screen.getByText('Nota R$ 2,00')).toBeInTheDocument()
    expect(screen.getByText('Moeda R$ 0,50')).toBeInTheDocument()

    // 5. Volta ao início
    await user.click(screen.getByRole('button', { name: /Nova compra/i }))
    await waitFor(() =>
      expect(screen.getByText('Bora passar as compras?')).toBeInTheDocument(),
    )
  })

  it('mantém o foco no campo de código após bip válido e após bip inválido', async () => {
    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'

      if (url === '/api/carrinho' && metodo === 'GET') {
        return respostaJson(CARRINHO_VAZIO)
      }
      if (url.startsWith('/api/produtos')) {
        return respostaJson({ produtos: [], total: 0 })
      }
      if (url === '/api/carrinho/itens' && metodo === 'POST') {
        const body = String(init?.body ?? '')
        if (body.includes('codigo=7892')) {
          return respostaJson(CARRINHO_CAFE)
        }
        return respostaJson({ erro: 'Não encontrado', codigo: 'NAO_ENCONTRADO' }, 404)
      }
      return respostaJson({}, 404)
    })

    const user = userEvent.setup()
    render(
      <MotionConfig reducedMotion="always">
        <MemoryRouter>
          <TotemPage />
        </MemoryRouter>
      </MotionConfig>,
    )

    await user.click(screen.getByRole('button', { name: /Começar compras/i }))
    const campo = screen.getByLabelText(/Bipa ou digita o código/i)

    // Bip válido (via Enter, simulando leitor de código de barras)
    await user.type(campo, '7892{Enter}')
    expect(await screen.findByText('Café torrado 250g')).toBeInTheDocument()
    await waitFor(() => expect(campo).toHaveFocus())

    // Bip inválido (NAO_ENCONTRADO)
    await user.type(campo, '9999{Enter}')
    expect(await screen.findByText('Ops, código não encontrado')).toBeInTheDocument()
    await waitFor(() => expect(campo).toHaveFocus())
  })

  it('permite passar produto e pagar usando apenas o teclado (Enter e Tab)', async () => {
    fetchMock.mockImplementation(async (input, init) => {
      const url = String(input)
      const metodo = init?.method ?? 'GET'
      if (url === '/api/carrinho' && metodo === 'GET') {
        return respostaJson(CARRINHO_VAZIO)
      }
      if (url.startsWith('/api/produtos')) {
        return respostaJson({ produtos: [], total: 0 })
      }
      if (url === '/api/carrinho/itens' && metodo === 'POST') {
        return respostaJson(CARRINHO_CAFE)
      }
      if (url === '/api/carrinho/pagamento' && metodo === 'POST') {
        return respostaJson(VENDA_CAFE, 201)
      }
      return respostaJson({}, 404)
    })

    const user = userEvent.setup()
    render(
      <MotionConfig reducedMotion="always">
        <MemoryRouter>
          <TotemPage />
        </MemoryRouter>
      </MotionConfig>,
    )

    // Foco inicial já nasce no botão "Começar compras" -> Enter abre o caixa
    const btnComecar = screen.getByRole('button', { name: /Começar compras/i })
    await waitFor(() => expect(btnComecar).toHaveFocus())
    await user.keyboard('{Enter}')

    // Foco vai automaticamente para o campo de código -> digita e pressiona Enter
    const campo = await screen.findByLabelText(/Bipa ou digita o código/i)
    await waitFor(() => expect(campo).toHaveFocus())
    await user.keyboard('7892{Enter}')
    expect(await screen.findByText('Café torrado 250g')).toBeInTheDocument()

    // Navega por Tab até o botão Pagar e pressiona Enter
    const btnPagar = screen.getByRole('button', { name: /^Pagar$/i })
    for (let i = 0; i < 30 && document.activeElement !== btnPagar; i += 1) {
      await user.tab()
    }
    expect(btnPagar).toHaveFocus()
    await user.keyboard('{Enter}')

    // Na tela de pagamento, foca o título -> Tab até o campo de valor recebido -> digita 20,00
    const campoRecebido = await screen.findByLabelText(/Valor recebido/i)
    for (let i = 0; i < 15 && document.activeElement !== campoRecebido; i += 1) {
      await user.tab()
    }
    expect(campoRecebido).toHaveFocus()
    await user.keyboard('20,00')

    // Tab até "Confirmar pagamento" e Enter
    const btnConfirmar = screen.getByRole('button', { name: /Confirmar pagamento/i })
    for (let i = 0; i < 30 && document.activeElement !== btnConfirmar; i += 1) {
      await user.tab()
    }
    expect(btnConfirmar).toHaveFocus()
    await user.keyboard('{Enter}')

    // Após pagar, foco vai para o título do recibo
    const tituloRecibo = await screen.findByRole('heading', { name: /Recibo Bip!/i })
    await waitFor(() => expect(tituloRecibo).toHaveFocus())

    // Próximo Tab leva a "Nova compra" -> Enter volta ao início com foco no botão inicial
    await user.tab()
    const btnNovaCompra = screen.getByRole('button', { name: /Nova compra/i })
    expect(btnNovaCompra).toHaveFocus()
    await user.keyboard('{Enter}')

    const btnInicioNovamente = await screen.findByRole('button', {
      name: /Começar compras/i,
    })
    await waitFor(() => expect(btnInicioNovamente).toHaveFocus())
  })
})
