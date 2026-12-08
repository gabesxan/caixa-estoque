// Camada MODEL (MVC) — Tipos exatos dos contratos da API em C (docs/contrato-api.md e docs/contrato-api-v2-caixa.md).
// Todos os valores monetários trafegam em centavos inteiros para evitar erro de ponto flutuante.

/** Aviso de sucesso em memória cuja gravação em disco ainda está pendente. */
export interface AvisoGravacao {
  aviso?: string
}

export interface Produto extends AvisoGravacao {
  codigo: string
  nome: string
  /** Preço de VENDA (o que o cliente paga). */
  preco_centavos: number
  quantidade: number
  estoque_minimo: number
  estoque_baixo: boolean
  /** Custo médio de COMPRA; 0 = não informado. */
  custo_centavos: number
  /** Margem em pontos-base (4250 = 42,50%); null quando não há custo. */
  margem_bp: number | null
  restrito_idade?: boolean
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
  /** Opcional: omitido equivale a 0 (não informado). */
  custo_centavos?: number
  restrito_idade?: boolean
}

export interface DadosEdicaoProduto {
  nome: string
  preco_centavos: number
  estoque_minimo: number
  /** Opcional: omitido significa "não mudar o custo". */
  custo_centavos?: number
  restrito_idade?: boolean
}

export interface ItemCarrinho {
  codigo: string
  nome: string
  preco_centavos: number
  quantidade: number
  subtotal_centavos: number
  disponivel: number
  restrito_idade?: boolean
  liberado?: boolean
}

export type MotivoAtendimento = 'ajuda' | 'idade'

export interface Atendimento {
  motivo: MotivoAtendimento
  estado: 'chamado'
}

export interface Carrinho extends AvisoGravacao {
  itens: ItemCarrinho[]
  total_centavos: number
  total_unidades: number
  pendente_atendente?: boolean
  atendimento?: Atendimento | null
}

export type FormaPagamento = 'dinheiro' | 'cartao' | 'pix'

export type EstadoPagamento = 'pendente' | 'recusado'

export type ResultadoSimulacaoPagamento = 'aprovado' | 'recusado'

export interface Pagamento {
  forma: 'cartao' | 'pix'
  estado: EstadoPagamento
  total_centavos: number
  tentativas: number
  pix_copia_cola?: string
}

export interface RespostaPagamento {
  pagamento: Pagamento | null
}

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
  demonstracao?: boolean
}

export interface RespostaVendas extends AvisoGravacao {
  vendas: Venda[]
  total: number
}

export type MotivoSaida = 'avaria' | 'vencimento' | 'uso_interno' | 'outro'

export type MotivoInventario =
  'erro_contagem' | 'perda_nao_registrada' | 'avaria' | 'outro'

export type TipoMovimento =
  | 'cadastro'
  | 'entrada'
  | 'saida'
  | 'inventario'
  | 'venda'
  | 'remocao'
  | 'cancelamento'
  | 'item_removido'
  | 'pagamento_recusado'
  | 'pagamento_desistido'
  | 'atendente_chamado'
  | 'atendente_liberado'

export interface Movimento {
  tipo: TipoMovimento
  codigo: string
  nome: string
  quantidade: number
  data: number
  /** E1/E2: null quando o tipo não tem motivo ou não houve observação. */
  motivo?: string | null
  observacao?: string | null
  /** Só no tipo "inventario"; null nos demais. */
  saldo_anterior?: number | null
  saldo_novo?: number | null
}

export interface RespostaMovimentacoes extends AvisoGravacao {
  movimentacoes: Movimento[]
}

export interface ItemContagemInventario {
  codigo: string
  contagem: number
}

export interface DadosInventario {
  itens: ItemContagemInventario[]
  motivo: MotivoInventario
  observacao?: string
}

export interface ItemResultadoInventario {
  codigo: string
  nome: string
  saldo_anterior: number
  contagem: number
  diferenca: number
}

export interface ResultadoInventario {
  conferidos: number
  ajustados: number
  motivo: MotivoInventario
  observacao: string | null
  itens: ItemResultadoInventario[]
}

export interface RespostaInventario extends AvisoGravacao {
  inventario: ResultadoInventario
}

export interface ResumoEstoque extends AvisoGravacao {
  total_produtos: number
  produtos_estoque_baixo: number
  /** Soma a PREÇO DE VENDA (quanto o estoque renderia no caixa). */
  valor_estoque_centavos: number
  /** Soma a CUSTO, só dos produtos com custo informado. */
  valor_estoque_custo_centavos: number
  /** Quantos produtos estão sem custo (fora da soma de custo). */
  produtos_sem_custo: number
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
  | 'PAGAMENTO_PENDENTE'
  | 'SEM_PAGAMENTO_PENDENTE'
  | 'AGUARDANDO_ATENDENTE'
  | 'SEM_MEMORIA'
  | 'ERRO_ARQUIVO'
  | 'EAN_INVALIDO'
  | 'FILA_VAZIA'
  | 'CAIXA_OCUPADO'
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
  pendente_atendente: false,
  atendimento: null,
}

export const RESUMO_VAZIO: ResumoEstoque = {
  total_produtos: 0,
  produtos_estoque_baixo: 0,
  valor_estoque_centavos: 0,
  valor_estoque_custo_centavos: 0,
  produtos_sem_custo: 0,
  total_vendas: 0,
  faturamento_centavos: 0,
  gravacao_ok: true,
}

// Fila de clientes (GET/POST /api/fila e POST /api/fila/chamar).
// Espelha a FILA dinâmica em C (model/fila_clientes.c): quem chega primeiro é atendido primeiro.
export interface ClienteFila {
  nome: string
  senha: number
}

export interface RespostaFila {
  atendendo: ClienteFila | null
  fila: ClienteFila[]
  tamanho: number
}
