// Camada SERVICE (MVC) — Único lugar da aplicação que chama fetch().
// Envia formulários em application/x-www-form-urlencoded (como a API em C espera)
// e converte respostas de erro { erro, codigo } em ErroApi.

import {
  ErroApi,
  type Carrinho,
  type CodigoErroApi,
  type DadosCadastroProduto,
  type DadosEdicaoProduto,
  type DadosInventario,
  type FormaPagamento,
  type MensagemApi,
  type MotivoAtendimento,
  type MotivoSaida,
  type PayloadErroApi,
  type Produto,
  type RespostaInventario,
  type RespostaMovimentacoes,
  type RespostaFila,
  type RespostaPagamento,
  type RespostaProdutos,
  type RespostaVendas,
  type ResultadoSimulacaoPagamento,
  type ResumoEstoque,
  type Venda,
} from '../models/contrato'
import { formatarContagensInventario } from '../models/estoque'

const BASE_API = '/api'
export const EVENTO_GRAVACAO = 'bip:gravacao'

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

  // O aviso é transversal: pode acompanhar uma venda, um movimento ou uma leitura.
  if (corpo && typeof corpo === 'object') {
    if ('aviso' in corpo && typeof corpo.aviso === 'string') {
      window.dispatchEvent(new CustomEvent(EVENTO_GRAVACAO, { detail: corpo.aviso }))
    } else if ('gravacao_ok' in corpo && corpo.gravacao_ok === true) {
      window.dispatchEvent(new CustomEvent(EVENTO_GRAVACAO, { detail: null }))
    }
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

// --- Rotas de Estoque ---

export function listarProdutos(opcoes?: {
  busca?: string
  baixo?: boolean
}): Promise<RespostaProdutos> {
  const query = new URLSearchParams()
  if (opcoes?.busca?.trim()) {
    query.set('busca', opcoes.busca.trim())
  }
  if (opcoes?.baixo) {
    query.set('baixo', '1')
  }
  const sufixo = query.toString() ? `?${query.toString()}` : ''
  return requisitar<RespostaProdutos>(`/produtos${sufixo}`)
}

export function buscarProdutos(busca: string): Promise<RespostaProdutos> {
  return listarProdutos({ busca })
}

export function obterProduto(codigo: string): Promise<Produto> {
  return requisitar<Produto>(`/produtos/${encodeURIComponent(codigo)}`)
}

export function criarProduto(dados: DadosCadastroProduto): Promise<Produto> {
  return requisitar<Produto>(
    '/produtos',
    opcoesFormulario('POST', {
      codigo: dados.codigo,
      nome: dados.nome,
      custo_centavos: dados.custo_centavos,
      preco_centavos: dados.preco_centavos,
      quantidade: dados.quantidade,
      estoque_minimo: dados.estoque_minimo,
      restrito_idade:
        dados.restrito_idade === undefined ? undefined : dados.restrito_idade ? 1 : 0,
    }),
  )
}

export function atualizarProduto(
  codigo: string,
  dados: DadosEdicaoProduto,
): Promise<Produto> {
  return requisitar<Produto>(
    `/produtos/${encodeURIComponent(codigo)}`,
    opcoesFormulario('PUT', {
      nome: dados.nome,
      custo_centavos: dados.custo_centavos,
      preco_centavos: dados.preco_centavos,
      estoque_minimo: dados.estoque_minimo,
      restrito_idade:
        dados.restrito_idade === undefined ? undefined : dados.restrito_idade ? 1 : 0,
    }),
  )
}

export function removerProduto(codigo: string): Promise<MensagemApi> {
  return requisitar<MensagemApi>(`/produtos/${encodeURIComponent(codigo)}`, {
    method: 'DELETE',
  })
}

export function registrarEntradaEstoque(
  codigo: string,
  quantidade: number,
  custoCentavos?: number,
): Promise<Produto> {
  return requisitar<Produto>(
    `/produtos/${encodeURIComponent(codigo)}/entrada`,
    opcoesFormulario('POST', { quantidade, custo_centavos: custoCentavos }),
  )
}

export function registrarSaidaEstoque(
  codigo: string,
  quantidade: number,
  motivo: MotivoSaida,
  observacao?: string,
): Promise<Produto> {
  const obsLimpa = observacao?.trim()
  return requisitar<Produto>(
    `/produtos/${encodeURIComponent(codigo)}/saida`,
    opcoesFormulario('POST', {
      quantidade,
      motivo,
      observacao: obsLimpa || undefined,
    }),
  )
}

export function registrarInventario(dados: DadosInventario): Promise<RespostaInventario> {
  const obsLimpa = dados.observacao?.trim()
  return requisitar<RespostaInventario>(
    '/inventario',
    opcoesFormulario('POST', {
      contagens: formatarContagensInventario(dados.itens),
      motivo: dados.motivo,
      observacao: obsLimpa || undefined,
    }),
  )
}

export function listarMovimentacoes(): Promise<RespostaMovimentacoes> {
  return requisitar<RespostaMovimentacoes>('/movimentacoes')
}

export function obterResumo(): Promise<ResumoEstoque> {
  return requisitar<ResumoEstoque>('/resumo')
}

export function listarVendas(): Promise<RespostaVendas> {
  return requisitar<RespostaVendas>('/vendas')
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

export function iniciarPagamentoSimulado(
  forma: 'cartao' | 'pix',
): Promise<RespostaPagamento> {
  return requisitar<RespostaPagamento>(
    '/carrinho/pagamento',
    opcoesFormulario('POST', { forma }),
  )
}

export function obterPagamento(): Promise<RespostaPagamento> {
  return requisitar<RespostaPagamento>('/pagamento')
}

export function simularPagamentoApi(
  resultado: ResultadoSimulacaoPagamento,
): Promise<Venda | RespostaPagamento> {
  return requisitar<Venda | RespostaPagamento>(
    '/pagamento/simular',
    opcoesFormulario('POST', { resultado }),
  )
}

export function cancelarPagamentoApi(): Promise<RespostaPagamento> {
  return requisitar<RespostaPagamento>('/pagamento', {
    method: 'DELETE',
  })
}

export function chamarAtendenteApi(motivo: MotivoAtendimento): Promise<Carrinho> {
  return requisitar<Carrinho>('/atendente/chamar', opcoesFormulario('POST', { motivo }))
}

export function liberarAtendenteApi(): Promise<Carrinho> {
  return requisitar<Carrinho>('/atendente/liberar', {
    method: 'POST',
  })
}

// ---- Fila de clientes ----

export function obterFila(): Promise<RespostaFila> {
  return requisitar<RespostaFila>('/fila')
}

/** Enqueue: o cliente entra no fim da fila e recebe a próxima senha. */
export function entrarNaFila(nome: string): Promise<RespostaFila> {
  return requisitar<RespostaFila>('/fila', opcoesFormulario('POST', { nome }))
}

/** Dequeue: chama o primeiro da fila para o caixa. */
export function chamarProximoDaFila(): Promise<RespostaFila> {
  return requisitar<RespostaFila>('/fila/chamar', { method: 'POST' })
}
