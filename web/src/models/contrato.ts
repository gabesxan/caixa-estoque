// Camada MODEL (MVC) — Tipos exatos do contrato da API em C (docs/contrato-api.md).
// Todos os valores monetários trafegam em centavos inteiros para evitar erro de ponto flutuante.

/** Aviso de sucesso em memória cuja gravação em disco ainda está pendente. */
export interface AvisoGravacao {
  aviso?: string
}

export interface Produto extends AvisoGravacao {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  estoque_minimo: number
  estoque_baixo: boolean
}

export interface RespostaProdutos extends AvisoGravacao {
  produtos: Produto[]
  total: number
}

export interface DadosCadastroProduto {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  estoque_minimo: number
}

export interface DadosEdicaoProduto {
  nome: string
  preco_centavos: number
  estoque_minimo: number
}

export interface ItemCarrinho {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  subtotal_centavos: number
  disponivel: number
}

export interface Carrinho extends AvisoGravacao {
  itens: ItemCarrinho[]
  total_centavos: number
  total_unidades: number
}

export type FormaPagamento = 'dinheiro' | 'cartao' | 'pix'

export interface ItemVenda {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
}

export interface CedulaTroco {
  valor_centavos: number
  quantidade: number
}

export interface Venda extends AvisoGravacao {
  id: number
  data: number
  forma: FormaPagamento
  itens: ItemVenda[]
  total_centavos: number
  recebido_centavos: number
  troco_centavos: number
  troco_detalhado: CedulaTroco[]
}

export interface RespostaVendas extends AvisoGravacao {
  vendas: Venda[]
  total: number
}

export type TipoMovimento =
  | 'cadastro'
  | 'entrada'
  | 'saida'
  | 'venda'
  | 'remocao'
  | 'cancelamento'
  | 'item_removido'

export interface Movimento {
  tipo: TipoMovimento
  codigo: string
  nome: string
  quantidade: number
  data: number
}

export interface RespostaMovimentacoes extends AvisoGravacao {
  movimentacoes: Movimento[]
}

export interface ResumoEstoque extends AvisoGravacao {
  total_produtos: number
  produtos_estoque_baixo: number
  valor_estoque_centavos: number
  total_vendas: number
  faturamento_centavos: number
  gravacao_ok: boolean
}

export interface MensagemApi extends AvisoGravacao {
  mensagem: string
}

export type CodigoErroApi =
  | 'NAO_ENCONTRADO'
  | 'DUPLICADO'
  | 'INVALIDO'
  | 'SEM_ESTOQUE'
  | 'EM_USO'
  | 'CARRINHO_VAZIO'
  | 'PAGAMENTO_INSUFICIENTE'
  | 'SEM_MEMORIA'
  | 'ERRO_ARQUIVO'
  | 'EAN_INVALIDO'
  | 'ROTA_INEXISTENTE'
  | 'REDE'
  | 'DESCONHECIDO'

export interface PayloadErroApi {
  erro: string
  codigo: CodigoErroApi
}

// Classe de erro padronizada lançada pela camada de serviço (src/services/api.ts).
export class ErroApi extends Error {
  readonly codigo: CodigoErroApi
  readonly status: number

  constructor(mensagem: string, codigo: CodigoErroApi, status: number) {
    super(mensagem)
    this.name = 'ErroApi'
    this.codigo = codigo
    this.status = status
  }
}

export const CARRINHO_VAZIO: Carrinho = {
  itens: [],
  total_centavos: 0,
  total_unidades: 0,
}

export const RESUMO_VAZIO: ResumoEstoque = {
  total_produtos: 0,
  produtos_estoque_baixo: 0,
  valor_estoque_centavos: 0,
  total_vendas: 0,
  faturamento_centavos: 0,
  gravacao_ok: true,
}
