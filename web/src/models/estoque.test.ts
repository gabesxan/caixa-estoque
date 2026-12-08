import { describe, expect, it } from 'vitest'
import {
  formatarMargemBruta,
  validarCustoOpcional,
  descreverTipoMovimento,
  formatarCentavosParaInput,
  mensagemErroEstoque,
  validarCadastroProduto,
  validarEdicaoProduto,
  validarQuantidadeMovimento,
} from './estoque'

describe('models/estoque', () => {
  it('valida cadastro de produto e converte reais para centavos', () => {
    const res = validarCadastroProduto({
      codigo: ' 7891000100103 ',
      nome: ' Água mineral 500ml ',
      custoReais: '1,55',
      precoReais: '2,50',
      quantidade: '40',
      estoqueMinimo: '10',
    })
    expect(res).toEqual({
      ok: true,
      dados: {
        codigo: '7891000100103',
        nome: 'Água mineral 500ml',
        custo_centavos: 155,
        preco_centavos: 250,
        quantidade: 40,
        estoque_minimo: 10,
      },
    })
  })

  it('rejeita cadastro com preço zerado, código inválido ou quantidade negativa', () => {
    expect(
      validarCadastroProduto({
        codigo: 'com espaco',
        nome: 'Item',
        precoReais: '5,00',
        quantidade: '1',
        estoqueMinimo: '1',
      }).ok,
    ).toBe(false)

    expect(
      validarCadastroProduto({
        codigo: '123',
        nome: 'Item',
        precoReais: '0,00',
        quantidade: '1',
        estoqueMinimo: '1',
      }).ok,
    ).toBe(false)

    expect(
      validarCadastroProduto({
        codigo: '123',
        nome: 'Item',
        precoReais: '5,00',
        quantidade: '-2',
        estoqueMinimo: '1',
      }).ok,
    ).toBe(false)
  })

  it('valida edição de produto e quantidade de movimentação', () => {
    expect(
      validarEdicaoProduto({
        nome: 'Café 250g',
        precoReais: '14,90',
        estoqueMinimo: '5',
      }),
    ).toEqual({
      ok: true,
      dados: { nome: 'Café 250g', preco_centavos: 1490, estoque_minimo: 5 },
    })

    expect(validarQuantidadeMovimento('5')).toEqual({ ok: true, dados: 5 })
    expect(validarQuantidadeMovimento('0').ok).toBe(false)
    expect(validarQuantidadeMovimento('abc').ok).toBe(false)
  })

  it('formata centavos para input e traduz erros EM_USO e DUPLICADO', () => {
    expect(formatarCentavosParaInput(1250)).toBe('12,50')
    expect(mensagemErroEstoque('EM_USO')).toBe('Esse produto está num carrinho aberto')
    expect(mensagemErroEstoque('DUPLICADO')).toContain('Já existe um produto')
    expect(descreverTipoMovimento('entrada')).toEqual({
      rotulo: 'Entrada',
      variante: 'positivo',
    })
  })

  it('descreve cancelamento e remoção de item sem confundir com saída de estoque', () => {
    expect(descreverTipoMovimento('cancelamento')).toEqual({
      rotulo: 'Compra cancelada',
      variante: 'neutro',
    })
    expect(descreverTipoMovimento('item_removido')).toEqual({
      rotulo: 'Item retirado do carrinho',
      variante: 'neutro',
    })
  })

  it('descreve eventos da simulação de pagamento', () => {
    expect(descreverTipoMovimento('pagamento_recusado')).toEqual({
      rotulo: 'Pagamento recusado',
      variante: 'neutro',
    })
    expect(descreverTipoMovimento('pagamento_desistido')).toEqual({
      rotulo: 'Pagamento desistido',
      variante: 'neutro',
    })
  })
})

it('preserva custo omitido e valida os centavos do lote', () => {
  expect(validarCustoOpcional('')).toEqual({ ok: true, dados: undefined })
  expect(validarCustoOpcional('3,20')).toEqual({ ok: true, dados: 320 })
  expect(validarCustoOpcional('0')).toEqual({ ok: true, dados: 0 })
  for (const invalido of ['-1', '1,234', '10000,01'])
    expect(validarCustoOpcional(invalido).ok).toBe(false)
})

it('exibe margem positiva, negativa, zero e custo desconhecido', () => {
  expect([3850, -1020, 0, null].map(formatarMargemBruta)).toEqual([
    '+38,5%',
    '-10,2%',
    '0,0%',
    '— sem custo',
  ])
})
