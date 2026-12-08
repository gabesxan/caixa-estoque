import { describe, expect, it } from 'vitest'
import {
  descreverDenominacao,
  formatarCentavos,
  mensagemErroCaixa,
  normalizarCodigo,
  parseReaisParaCentavos,
  sugerirValoresDinheiro,
  validarCodigo,
} from './formatadores'

describe('models/formatadores', () => {
  it('formata valores em centavos no padrão brasileiro', () => {
    expect(formatarCentavos(0)).toBe('R$ 0,00')
    expect(formatarCentavos(250)).toBe('R$ 2,50')
    expect(formatarCentavos(499)).toBe('R$ 4,99')
    expect(formatarCentavos(123456)).toBe('R$ 1.234,56')
    expect(formatarCentavos(-150)).toBe('-R$ 1,50')
  })

  it('normaliza e valida códigos de barras', () => {
    expect(normalizarCodigo('  7891000100103  ')).toBe('7891000100103')
    expect(validarCodigo('7891000100103')).toBe(true)
    expect(validarCodigo('SKU01A')).toBe(true)
    expect(validarCodigo('QA-1')).toBe(false)
    expect(validarCodigo('A'.repeat(31))).toBe(true)
    expect(validarCodigo('A'.repeat(32))).toBe(false)
    expect(validarCodigo('')).toBe(false)
    expect(validarCodigo('   ')).toBe(false)
    expect(validarCodigo('com espaco')).toBe(false)
  })

  it('converte texto digitado em reais para centavos inteiros', () => {
    expect(parseReaisParaCentavos('10')).toBe(1000)
    expect(parseReaisParaCentavos('10,50')).toBe(1050)
    expect(parseReaisParaCentavos('10.5')).toBe(1050)
    expect(parseReaisParaCentavos('R$ 2,05')).toBe(205)
    expect(parseReaisParaCentavos('')).toBeNull()
    expect(parseReaisParaCentavos('-5')).toBeNull()
    expect(parseReaisParaCentavos('10,999')).toBeNull()
  })

  it('classifica cédulas e moedas brasileiras', () => {
    expect(descreverDenominacao(500)).toEqual({
      tipo: 'cedula',
      rotulo: 'Nota R$ 5,00',
      valorFormatado: 'R$ 5,00',
    })
    expect(descreverDenominacao(100)).toEqual({
      tipo: 'moeda',
      rotulo: 'Moeda R$ 1,00',
      valorFormatado: 'R$ 1,00',
    })
    expect(descreverDenominacao(50)).toEqual({
      tipo: 'moeda',
      rotulo: 'Moeda R$ 0,50',
      valorFormatado: 'R$ 0,50',
    })
  })

  it('devolve as mensagens oficiais do CMO para erros do caixa', () => {
    expect(mensagemErroCaixa('NAO_ENCONTRADO')).toBe('Ops, código não encontrado')
    expect(mensagemErroCaixa('SEM_ESTOQUE')).toBe('Esgotado na prateleira')
    expect(mensagemErroCaixa('EAN_INVALIDO')).toBe(
      'Código inválido — confira os números ou o dígito verificador',
    )
  })

  it('sugere valores rápidos em dinheiro sempre maiores ou iguais ao total', () => {
    expect(sugerirValoresDinheiro(750)).toEqual([750, 1000, 2000, 5000])
    expect(sugerirValoresDinheiro(0)).toEqual([])
  })
})
