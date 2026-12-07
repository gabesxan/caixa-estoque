// Camada SERVICE (MVC) — Único lugar da aplicação que chama fetch().
// Envia formulários em application/x-www-form-urlencoded (como a API em C espera)
// e converte respostas de erro { erro, codigo } em ErroApi.

import {
  ErroApi,
  type Carrinho,
  type CodigoErroApi,
  type FormaPagamento,
  type PayloadErroApi,
  type RespostaProdutos,
  type Venda,
} from '../models/contrato'

const BASE_API = '/api'

/**
 * Monta um corpo application/x-www-form-urlencoded a partir de um dicionário simples.
 */
function montarFormulario(campos: Record<string, string | number | undefined>): string {
  const params = new URLSearchParams()
  for (const [chave, valor] of Object.entries(campos)) {
    if (valor !== undefined) {
      params.append(chave, String(valor))
    }
  }
  return params.toString()
}

/**
 * Função interna central de requisição.
 * Sempre trata erro de rede, JSON de erro { erro, codigo } e status HTTP não-2xx.
 */
async function requisitar<T>(caminho: string, opcoes?: RequestInit): Promise<T> {
  let resposta: Response
  try {
    resposta = await fetch(`${BASE_API}${caminho}`, opcoes)
  } catch {
    throw new ErroApi('Sem conexão com o servidor do caixa', 'REDE', 0)
  }

  let corpo: unknown = null
  const texto = await resposta.text()
  if (texto.length > 0) {
    try {
      corpo = JSON.parse(texto)
    } catch {
      corpo = null
    }
  }

  if (!resposta.ok) {
    const erroPayload = corpo as Partial<PayloadErroApi> | null
    const codigo: CodigoErroApi = erroPayload?.codigo ?? 'DESCONHECIDO'
    const mensagem = erroPayload?.erro ?? `Erro HTTP ${resposta.status}`
    throw new ErroApi(mensagem, codigo, resposta.status)
  }

  return corpo as T
}

function opcoesFormulario(
  metodo: 'POST' | 'PUT',
  campos: Record<string, string | number | undefined>,
): RequestInit {
  return {
    method: metodo,
    headers: {
      'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8',
    },
    body: montarFormulario(campos),
  }
}

// --- Rotas de Consulta de Produtos (usadas nas sugestões por nome no totem) ---

export function buscarProdutos(busca: string): Promise<RespostaProdutos> {
  const query = new URLSearchParams()
  if (busca.trim()) {
    query.set('busca', busca.trim())
  }
  const sufixo = query.toString() ? `?${query.toString()}` : ''
  return requisitar<RespostaProdutos>(`/produtos${sufixo}`)
}

// --- Rotas do Caixa de Autoatendimento ---

export function obterCarrinho(): Promise<Carrinho> {
  return requisitar<Carrinho>('/carrinho')
}

export function adicionarItemCarrinho(codigo: string, quantidade = 1): Promise<Carrinho> {
  return requisitar<Carrinho>(
    '/carrinho/itens',
    opcoesFormulario('POST', { codigo, quantidade }),
  )
}

export function atualizarQuantidadeItem(
  codigo: string,
  quantidade: number,
): Promise<Carrinho> {
  return requisitar<Carrinho>(
    `/carrinho/itens/${encodeURIComponent(codigo)}`,
    opcoesFormulario('PUT', { quantidade }),
  )
}

export function removerItemCarrinho(codigo: string): Promise<Carrinho> {
  return requisitar<Carrinho>(`/carrinho/itens/${encodeURIComponent(codigo)}`, {
    method: 'DELETE',
  })
}

export function cancelarCarrinho(): Promise<Carrinho> {
  return requisitar<Carrinho>('/carrinho', {
    method: 'DELETE',
  })
}

export function finalizarPagamento(
  forma: FormaPagamento,
  recebidoCentavos?: number,
): Promise<Venda> {
  return requisitar<Venda>(
    '/carrinho/pagamento',
    opcoesFormulario('POST', {
      forma,
      recebido_centavos: forma === 'dinheiro' ? recebidoCentavos : undefined,
    }),
  )
}
