// Camada MODEL (MVC) — Regras puras e validações da tela do Gerente/Estoque.
// Mantém a conversão de preço (reais -> centavos) e mensagens de erro desacopladas da UI.

import type {
  CodigoErroApi,
  DadosCadastroProduto,
  DadosEdicaoProduto,
  DadosInventario,
  ItemContagemInventario,
  MotivoInventario,
  MotivoSaida,
  TipoMovimento,
} from './contrato'
import { normalizarCodigo, parseReaisParaCentavos, validarCodigo } from './formatadores'

const QUANTIDADE_MAXIMA_ESTOQUE = 100_000
const encoderUtf8 = new TextEncoder()

export const OPCOES_MOTIVO_SAIDA: ReadonlyArray<{ valor: MotivoSaida; rotulo: string }> =
  [
    { valor: 'avaria', rotulo: 'Avaria' },
    { valor: 'vencimento', rotulo: 'Vencimento' },
    { valor: 'uso_interno', rotulo: 'Uso interno' },
    { valor: 'outro', rotulo: 'Outro' },
  ]

export const OPCOES_MOTIVO_INVENTARIO: ReadonlyArray<{
  valor: MotivoInventario
  rotulo: string
}> = [
  { valor: 'erro_contagem', rotulo: 'Erro de contagem' },
  { valor: 'perda_nao_registrada', rotulo: 'Perda não registrada' },
  { valor: 'avaria', rotulo: 'Avaria' },
  { valor: 'outro', rotulo: 'Outro' },
]

const ROTULOS_MOTIVOS: Record<string, string> = {
  avaria: 'Avaria',
  vencimento: 'Vencimento',
  uso_interno: 'Uso interno',
  erro_contagem: 'Erro de contagem',
  perda_nao_registrada: 'Perda não registrada',
  outro: 'Outro',
}

export function rotuloMotivoEstoque(motivo?: string | null): string | null {
  if (!motivo) return null
  return ROTULOS_MOTIVOS[motivo] ?? motivo
}

export interface CamposFormularioProduto {
  codigo: string
  nome: string
  custoReais?: string
  precoReais: string
  quantidade: string
  estoqueMinimo: string
  restritoIdade?: boolean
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
      ...(campos.restritoIdade !== undefined
        ? { restrito_idade: campos.restritoIdade }
        : {}),
    },
  }
}

/**
 * Valida o formulário de edição de produto (código e quantidade não mudam no PUT).
 */
export function validarEdicaoProduto(
  campos: Pick<
    CamposFormularioProduto,
    'nome' | 'precoReais' | 'estoqueMinimo' | 'custoReais' | 'restritoIdade'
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
      ...(campos.restritoIdade !== undefined
        ? { restrito_idade: campos.restritoIdade }
        : {}),
    },
  }
}

/**
 * Valida observação opcional para saída/inventário (até 100 bytes UTF-8, sem ';' nem quebra de linha).
 */
export function validarObservacaoOpcional(
  texto = '',
): ResultadoValidacao<string | undefined> {
  const limpa = texto.trim()
  if (!limpa) return { ok: true, dados: undefined }
  if (/[;\r\n]/.test(limpa)) {
    return {
      ok: false,
      erro: 'A observação não pode conter ponto e vírgula (;) nem quebra de linha.',
    }
  }
  if (encoderUtf8.encode(limpa).length > 100) {
    return {
      ok: false,
      erro: 'A observação deve ter no máximo 100 bytes.',
    }
  }
  return { ok: true, dados: limpa }
}

/**
 * Valida quantidade, motivo obrigatório e observação opcional de uma saída manual.
 */
export function validarSaidaEstoque(campos: {
  quantidade: string
  motivo: string
  observacao?: string
}): ResultadoValidacao<{
  quantidade: number
  motivo: MotivoSaida
  observacao?: string
}> {
  const qtd = validarQuantidadeMovimento(campos.quantidade)
  if (!qtd.ok) return qtd

  const motivoValido = OPCOES_MOTIVO_SAIDA.find((op) => op.valor === campos.motivo)
  if (!motivoValido) {
    return { ok: false, erro: 'Selecione o motivo da saída.' }
  }

  const obs = validarObservacaoOpcional(campos.observacao)
  if (!obs.ok) return obs

  return {
    ok: true,
    dados: {
      quantidade: qtd.dados,
      motivo: motivoValido.valor,
      observacao: obs.dados,
    },
  }
}

export type ResultadoDiferencaInventario =
  | {
      valida: true
      contagem: number
      diferenca: number
      rotulo: string
      variante: 'bateu' | 'sobra' | 'diferenca'
    }
  | { valida: false; erro: string }

/**
 * Calcula a diferença entre a contagem física digitada e o saldo do sistema, sem tom acusatório.
 */
export function descreverDiferencaInventario(
  saldoSistema: number,
  contagemTexto: string,
): ResultadoDiferencaInventario | null {
  if (!contagemTexto.trim()) return null
  const contagem = parseInteiroNaoNegativo(contagemTexto)
  if (contagem === null || contagem > QUANTIDADE_MAXIMA_ESTOQUE) {
    return {
      valida: false,
      erro: `Digite um inteiro de 0 a ${QUANTIDADE_MAXIMA_ESTOQUE}`,
    }
  }
  const diferenca = contagem - saldoSistema
  if (diferenca === 0) {
    return { valida: true, contagem, diferenca: 0, rotulo: 'Bateu', variante: 'bateu' }
  }
  if (diferenca > 0) {
    return {
      valida: true,
      contagem,
      diferenca,
      rotulo: `Sobra (+${diferenca})`,
      variante: 'sobra',
    }
  }
  return {
    valida: true,
    contagem,
    diferenca,
    rotulo: `Diferença (${diferenca})`,
    variante: 'diferenca',
  }
}

/**
 * Serializa contagens do inventário no formato esperado pelo contrato: codigo:contagem separados por vírgula.
 */
export function formatarContagensInventario(itens: ItemContagemInventario[]): string {
  return itens.map((item) => `${item.codigo}:${item.contagem}`).join(',')
}

/**
 * Valida o lote do inventário enviando apenas os produtos com contagem digitada.
 */
export function validarInventario(
  contagens: Record<string, string>,
  motivo: string,
  observacao = '',
): ResultadoValidacao<DadosInventario> {
  const itens: ItemContagemInventario[] = []
  for (const [codigo, texto] of Object.entries(contagens)) {
    if (!texto.trim()) continue
    const contagem = parseInteiroNaoNegativo(texto)
    if (contagem === null || contagem > QUANTIDADE_MAXIMA_ESTOQUE) {
      return {
        ok: false,
        erro: `Contagem inválida para o produto ${codigo} (use inteiro de 0 a ${QUANTIDADE_MAXIMA_ESTOQUE}).`,
      }
    }
    itens.push({ codigo, contagem })
  }

  if (itens.length === 0) {
    return {
      ok: false,
      erro: 'Preencha a contagem física de pelo menos um produto.',
    }
  }
  if (itens.length > 100) {
    return {
      ok: false,
      erro: 'Envie no máximo 100 produtos por conferência de inventário.',
    }
  }

  const motivoValido = OPCOES_MOTIVO_INVENTARIO.find((op) => op.valor === motivo)
  if (!motivoValido) {
    return { ok: false, erro: 'Selecione o motivo do ajuste.' }
  }

  const obs = validarObservacaoOpcional(observacao)
  if (!obs.ok) return obs

  return {
    ok: true,
    dados: {
      itens,
      motivo: motivoValido.valor,
      observacao: obs.dados,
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
  variante: 'positivo' | 'alerta' | 'erro' | 'neutro' | 'escuro'
} {
  switch (tipo) {
    case 'cadastro':
      return { rotulo: 'Cadastro', variante: 'neutro' }
    case 'entrada':
      return { rotulo: 'Entrada', variante: 'positivo' }
    case 'saida':
      return { rotulo: 'Saída', variante: 'alerta' }
    case 'inventario':
      return { rotulo: 'Inventário', variante: 'escuro' }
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
    case 'PAGAMENTO_PENDENTE':
      return 'Tem um pagamento em andamento no caixa — finalize ou desista antes de ajustar o estoque'
    case 'DUPLICADO':
      return 'Já existe um produto cadastrado com esse código'
    case 'EAN_INVALIDO':
      return 'Código inválido — confira os números ou o dígito verificador'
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
