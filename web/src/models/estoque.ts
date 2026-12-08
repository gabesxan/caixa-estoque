// Camada MODEL (MVC) — Regras puras e validações da tela do Gerente/Estoque.
// Mantém a conversão de preço (reais -> centavos) e mensagens de erro desacopladas da UI.

import type {
  CodigoErroApi,
  DadosCadastroProduto,
  DadosEdicaoProduto,
  TipoMovimento,
} from './contrato'
import { normalizarCodigo, parseReaisParaCentavos, validarCodigo } from './formatadores'

export interface CamposFormularioProduto {
  codigo: string
  nome: string
  custoReais?: string
  precoReais: string
  quantidade: string
  estoqueMinimo: string
}

export type ResultadoValidacao<T> = { ok: true; dados: T } | { ok: false; erro: string }

export function validarCustoOpcional(texto = ''): ResultadoValidacao<number | undefined> {
  if (!texto.trim()) return { ok: true, dados: undefined }
  const centavos = parseReaisParaCentavos(texto)
  if (centavos === null || centavos > 1_000_000) {
    return {
      ok: false,
      erro: 'Informe um custo entre R$ 0,00 e R$ 10.000,00, com até duas casas decimais.',
    }
  }
  return { ok: true, dados: centavos }
}

export function formatarMargemBruta(pontosBase: number | null): string {
  if (pontosBase == null) return '— sem custo'
  return (
    (pontosBase / 100).toLocaleString('pt-BR', {
      minimumFractionDigits: 1,
      maximumFractionDigits: 1,
      signDisplay: 'exceptZero',
    }) + '%'
  )
}

function parseInteiroNaoNegativo(texto: string): number | null {
  const limpo = texto.trim()
  if (!/^\d+$/.test(limpo)) return null
  const numero = Number.parseInt(limpo, 10)
  return Number.isSafeInteger(numero) ? numero : null
}

/**
 * Valida o formulário de cadastro de produto e converte o preço de reais para centavos.
 */
export function validarCadastroProduto(
  campos: CamposFormularioProduto,
): ResultadoValidacao<DadosCadastroProduto> {
  const codigo = normalizarCodigo(campos.codigo)
  if (!validarCodigo(codigo)) {
    return { ok: false, erro: 'Informe um código válido (sem espaços).' }
  }

  const nome = campos.nome.trim()
  if (nome.length < 2) {
    return { ok: false, erro: 'Informe o nome do produto (mínimo 2 caracteres).' }
  }

  const custo = validarCustoOpcional(campos.custoReais)
  if (!custo.ok) return custo

  const precoCentavos = parseReaisParaCentavos(campos.precoReais)
  if (precoCentavos === null || precoCentavos <= 0) {
    return { ok: false, erro: 'Informe um preço válido maior que R$ 0,00.' }
  }

  const quantidade = parseInteiroNaoNegativo(campos.quantidade)
  if (quantidade === null) {
    return { ok: false, erro: 'Informe uma quantidade inicial inteira (0 ou mais).' }
  }

  const estoqueMinimo = parseInteiroNaoNegativo(campos.estoqueMinimo)
  if (estoqueMinimo === null) {
    return { ok: false, erro: 'Informe um estoque mínimo inteiro (0 ou mais).' }
  }

  return {
    ok: true,
    dados: {
      codigo,
      nome,
      custo_centavos: custo.dados,
      preco_centavos: precoCentavos,
      quantidade,
      estoque_minimo: estoqueMinimo,
    },
  }
}

/**
 * Valida o formulário de edição de produto (código e quantidade não mudam no PUT).
 */
export function validarEdicaoProduto(
  campos: Pick<
    CamposFormularioProduto,
    'nome' | 'precoReais' | 'estoqueMinimo' | 'custoReais'
  >,
): ResultadoValidacao<DadosEdicaoProduto> {
  const nome = campos.nome.trim()
  if (nome.length < 2) {
    return { ok: false, erro: 'Informe o nome do produto (mínimo 2 caracteres).' }
  }

  const custo = validarCustoOpcional(campos.custoReais)
  if (!custo.ok) return custo

  const precoCentavos = parseReaisParaCentavos(campos.precoReais)
  if (precoCentavos === null || precoCentavos <= 0) {
    return { ok: false, erro: 'Informe um preço válido maior que R$ 0,00.' }
  }

  const estoqueMinimo = parseInteiroNaoNegativo(campos.estoqueMinimo)
  if (estoqueMinimo === null) {
    return { ok: false, erro: 'Informe um estoque mínimo inteiro (0 ou mais).' }
  }

  return {
    ok: true,
    dados: {
      nome,
      custo_centavos: custo.dados,
      preco_centavos: precoCentavos,
      estoque_minimo: estoqueMinimo,
    },
  }
}

/**
 * Valida a quantidade de uma movimentação manual de entrada ou saída (inteiro >= 1).
 */
export function validarQuantidadeMovimento(texto: string): ResultadoValidacao<number> {
  const quantidade = parseInteiroNaoNegativo(texto)
  if (quantidade === null || quantidade <= 0) {
    return { ok: false, erro: 'Informe uma quantidade inteira maior que zero.' }
  }
  return { ok: true, dados: quantidade }
}

/**
 * Converte centavos inteiros para texto editável no input de preço (ex.: 1250 -> "12,50").
 */
export function formatarCentavosParaInput(centavos: number): string {
  return (centavos / 100).toFixed(2).replace('.', ',')
}

/**
 * Rótulo e categoria visual de cada tipo de movimentação do histórico.
 */
export function descreverTipoMovimento(tipo: TipoMovimento): {
  rotulo: string
  variante: 'positivo' | 'alerta' | 'erro' | 'neutro'
} {
  switch (tipo) {
    case 'cadastro':
      return { rotulo: 'Cadastro', variante: 'neutro' }
    case 'entrada':
      return { rotulo: 'Entrada', variante: 'positivo' }
    case 'saida':
      return { rotulo: 'Saída', variante: 'alerta' }
    case 'venda':
      return { rotulo: 'Venda', variante: 'positivo' }
    case 'pagamento_recusado':
      return { rotulo: 'Pagamento recusado', variante: 'neutro' }
    case 'pagamento_desistido':
      return { rotulo: 'Pagamento desistido', variante: 'neutro' }
    case 'atendente_chamado':
      return { rotulo: 'Atendente chamado', variante: 'neutro' }
    case 'atendente_liberado':
      return { rotulo: 'Liberação +18 pelo atendente', variante: 'neutro' }
    case 'inventario':
      return { rotulo: 'Ajuste de inventário', variante: 'alerta' }
    case 'cancelamento':
      return { rotulo: 'Compra cancelada', variante: 'neutro' }
    case 'item_removido':
      return { rotulo: 'Item retirado do carrinho', variante: 'neutro' }
    case 'remocao':
      return { rotulo: 'Remoção', variante: 'erro' }
  }
}

/**
 * Traduz códigos de erro da API nas telas de gestão de estoque.
 */
export function mensagemErroEstoque(codigo: CodigoErroApi, fallback?: string): string {
  switch (codigo) {
    case 'EM_USO':
      return 'Esse produto está num carrinho aberto'
    case 'DUPLICADO':
      return 'Já existe um produto cadastrado com esse código'
    case 'INVALIDO':
      return fallback || 'Confira os dados preenchidos no formulário'
    case 'SEM_ESTOQUE':
      return 'Quantidade maior que o estoque disponível'
    case 'NAO_ENCONTRADO':
      return 'Produto não encontrado no estoque'
    case 'REDE':
      return 'Sem conexão com o servidor de estoque'
    default:
      return fallback || 'Não foi possível concluir a operação agora.'
  }
}
