// Camada MODEL (MVC) — Tipos exatos do contrato da API em C (docs/contrato-api.md).
// Todos os valores monetários trafegam em centavos inteiros para evitar erro de ponto flutuante.

export interface Produto {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  estoque_minimo: number
  estoque_baixo: boolean
}

export interface RespostaProdutos {
  produtos: Produto[]
  total: number
}

export interface ItemCarrinho {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  subtotal_centavos: number
  disponivel: number
}

export interface Carrinho {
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

export interface Venda {
  id: number
  data: number
  forma: FormaPagamento
  itens: ItemVenda[]
  total_centavos: number
  recebido_centavos: number
  troco_centavos: number
  troco_detalhado: CedulaTroco[]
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
