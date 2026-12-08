// Camada MODEL (MVC) — Funções puras de formatação, validação e mensagens do totem.
// Sem dependência de React ou fetch, o que torna os testes diretos e determinísticos.

import type { CodigoErroApi, FormaPagamento, MotivoAtendimento } from './contrato'

/**
 * Formata um valor inteiro em centavos para moeda brasileira (ex.: 499 -> "R$ 4,99").
 * Usa separador de milhar com ponto e decimal com vírgula, com espaço simples após "R$".
 */
export function formatarCentavos(centavos: number): string {
  const negativo = centavos < 0
  const absoluto = Math.round(Math.abs(centavos))
  const reais = Math.floor(absoluto / 100)
  const resto = absoluto % 100
  const reaisStr = reais.toString().replace(/\B(?=(\d{3})+(?!\d))/g, '.')
  const restoStr = resto.toString().padStart(2, '0')
  return `${negativo ? '-' : ''}R$ ${reaisStr},${restoStr}`
}

/**
 * Remove espaços nas pontas de um código de barras ou termo digitado.
 */
export function normalizarCodigo(entrada: string): string {
  return entrada.trim()
}

/**
 * Valida o código com a MESMA regra da API em C (produto_validar):
 * 1 a 31 letras ou dígitos ASCII, sem espaço, hífen, ponto ou acento.
 * O dígito verificador do EAN é conferido só na API.
 */
export function validarCodigo(entrada: string): boolean {
  const limpo = normalizarCodigo(entrada)
  return /^[A-Za-z0-9]{1,31}$/.test(limpo)
}

/**
 * Converte um texto digitado em reais (ex.: "10,50", "10.5", "20") para centavos inteiros.
 * Retorna null se o texto estiver vazio, negativo ou malformado.
 */
export function parseReaisParaCentavos(entrada: string): number | null {
  const limpo = entrada.trim().replace(/^R\$\s*/i, '')
  if (!limpo) return null
  // Aceita ponto ou vírgula como separador decimal (máximo 2 casas).
  const match = /^(\d+)(?:[.,](\d{1,2}))?$/.exec(limpo)
  if (!match) return null
  const reais = Number.parseInt(match[1], 10)
  const fracao = (match[2] ?? '').padEnd(2, '0')
  const centavos = Number.parseInt(fracao, 10)
  return reais * 100 + centavos
}

/**
 * Formata um timestamp Unix (em segundos) para data/hora legível em pt-BR.
 */
export function formatarDataUnix(segundos: number): string {
  const data = new Date(segundos * 1000)
  const dia = String(data.getDate()).padStart(2, '0')
  const mes = String(data.getMonth() + 1).padStart(2, '0')
  const ano = data.getFullYear()
  const hora = String(data.getHours()).padStart(2, '0')
  const min = String(data.getMinutes()).padStart(2, '0')
  return `${dia}/${mes}/${ano} ${hora}:${min}`
}

/**
 * Classifica uma denominação do troco brasileiro (cédula >= R$ 2,00; moeda <= R$ 1,00).
 */
export function descreverDenominacao(valorCentavos: number): {
  tipo: 'cedula' | 'moeda'
  rotulo: string
  valorFormatado: string
} {
  const valorFormatado = formatarCentavos(valorCentavos)
  const tipo = valorCentavos >= 200 ? 'cedula' : 'moeda'
  const rotulo = tipo === 'cedula' ? `Nota ${valorFormatado}` : `Moeda ${valorFormatado}`
  return { tipo, rotulo, valorFormatado }
}

/**
 * Rótulo amigável para a forma de pagamento.
 */
export function rotuloFormaPagamento(forma: FormaPagamento): string {
  switch (forma) {
    case 'dinheiro':
      return 'Dinheiro'
    case 'cartao':
      return 'Cartão'
    case 'pix':
      return 'Pix'
  }
}

/**
 * Rótulo do motivo do chamado de atendente no overlay do totem.
 */
export function rotuloMotivoAtendimento(motivo: MotivoAtendimento): string {
  return motivo === 'idade' ? 'Motivo: Conferência +18' : 'Motivo: Ajuda no caixa'
}

/**
 * Traduz o código de erro da API para o tom direto de mercadinho definido pelo CMO.
 */
export function mensagemErroCaixa(codigo: CodigoErroApi, fallback?: string): string {
  switch (codigo) {
    case 'NAO_ENCONTRADO':
      return 'Ops, código não encontrado'
    case 'SEM_ESTOQUE':
      return 'Esgotado na prateleira'
    case 'PAGAMENTO_INSUFICIENTE':
      return 'Valor recebido menor que o total da compra'
    case 'PAGAMENTO_PENDENTE':
      return 'Tem um pagamento em andamento'
    case 'SEM_PAGAMENTO_PENDENTE':
      return 'Não há pagamento aguardando confirmação'
    case 'AGUARDANDO_ATENDENTE':
      return 'Tem item +18 no cupom — chame o atendente para liberar o pagamento'
    case 'CARRINHO_VAZIO':
      return 'Passe pelo menos um item antes de pagar'
    case 'INVALIDO':
      return fallback || 'Confira os dados digitados'
    case 'EAN_INVALIDO':
      return 'Código inválido — confira os números ou o dígito verificador'
    case 'REDE':
      return 'Sem conexão com o servidor do caixa'
    default:
      return fallback || 'Não foi possível concluir agora. Tente novamente.'
  }
}

/**
 * Gera sugestões de valores rápidos de pagamento em dinheiro (sempre >= total).
 * Inclui o valor exato e notas comuns acima do total.
 */
export function sugerirValoresDinheiro(totalCentavos: number): number[] {
  if (totalCentavos <= 0) return []
  const notas = [200, 500, 1000, 2000, 5000, 10000, 20000]
  const sugestoes = new Set<number>([totalCentavos])
  for (const nota of notas) {
    if (nota > totalCentavos && sugestoes.size < 4) {
      sugestoes.add(nota)
    }
  }
  // Se o total for alto, oferece o próximo múltiplo de R$ 50,00.
  if (sugestoes.size < 4) {
    const proximo50 = Math.ceil((totalCentavos + 1) / 5000) * 5000
    sugestoes.add(proximo50)
  }
  return Array.from(sugestoes).sort((a, b) => a - b)
}
