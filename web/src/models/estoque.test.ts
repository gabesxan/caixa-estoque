import { describe, expect, it } from 'vitest'
import {
  descreverDiferencaInventario,
  descreverTipoMovimento,
  formatarCentavosParaInput,
  formatarContagensInventario,
  formatarMargemBruta,
  mensagemErroEstoque,
  rotuloMotivoEstoque,
  validarCadastroProduto,
  validarCustoOpcional,
  validarEdicaoProduto,
  validarInventario,
  validarQuantidadeMovimento,
  validarSaidaEstoque,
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

it('inclui restrito_idade quando informado no cadastro e edição', () => {
  const cadastro = validarCadastroProduto({
    codigo: '7896045523412',
    nome: 'Heineken 350ml',
    precoReais: '5,99',
    quantidade: '24',
    estoqueMinimo: '6',
    restritoIdade: true,
  })
  expect(cadastro.ok && cadastro.dados.restrito_idade).toBe(true)

  const edicao = validarEdicaoProduto({
    nome: 'Heineken 350ml',
    precoReais: '5,99',
    estoqueMinimo: '6',
    restritoIdade: false,
  })
  expect(edicao.ok && edicao.dados.restrito_idade).toBe(false)
})

it('exige motivo válido e valida observação em bytes na saída manual', () => {
  expect(
    validarSaidaEstoque({
      quantidade: '2',
      motivo: '',
      observacao: '',
    }).ok,
  ).toBe(false)

  expect(
    validarSaidaEstoque({
      quantidade: '2',
      motivo: 'avaria',
      observacao: 'garrafa; quebrada',
    }).ok,
  ).toBe(false)

  // 51 caracteres acentuados em UTF-8 ultrapassam 100 bytes.
  expect(
    validarSaidaEstoque({
      quantidade: '2',
      motivo: 'avaria',
      observacao: 'á'.repeat(51),
    }).ok,
  ).toBe(false)

  expect(
    validarSaidaEstoque({
      quantidade: '3',
      motivo: 'vencimento',
      observacao: '  lote vencido  ',
    }),
  ).toEqual({
    ok: true,
    dados: { quantidade: 3, motivo: 'vencimento', observacao: 'lote vencido' },
  })
})

it('calcula diferenças do inventário e envia somente itens preenchidos', () => {
  expect(descreverDiferencaInventario(10, '')).toBeNull()
  expect(descreverDiferencaInventario(10, 'abc')?.valida).toBe(false)
  expect(descreverDiferencaInventario(10, '10')).toMatchObject({
    valida: true,
    diferenca: 0,
    rotulo: 'Bateu',
    variante: 'bateu',
  })
  expect(descreverDiferencaInventario(10, '16')).toMatchObject({
    valida: true,
    diferenca: 6,
    rotulo: 'Sobra (+6)',
    variante: 'sobra',
  })
  expect(descreverDiferencaInventario(10, '8')).toMatchObject({
    valida: true,
    diferenca: -2,
    rotulo: 'Diferença (-2)',
    variante: 'diferenca',
  })

  expect(validarInventario({ '7891': '', '7892': '12' }, '', 'obs').ok).toBe(false)
  expect(validarInventario({ '7891': '' }, 'erro_contagem', '').ok).toBe(false)

  const valido = validarInventario(
    { '7891': '30', '7892': '', '7893': '0' },
    'erro_contagem',
    'Contagem semanal',
  )
  expect(valido).toEqual({
    ok: true,
    dados: {
      itens: [
        { codigo: '7891', contagem: 30 },
        { codigo: '7893', contagem: 0 },
      ],
      motivo: 'erro_contagem',
      observacao: 'Contagem semanal',
    },
  })
  if (valido.ok) {
    expect(formatarContagensInventario(valido.dados.itens)).toBe('7891:30,7893:0')
  }
  expect(descreverTipoMovimento('inventario')).toEqual({
    rotulo: 'Inventário',
    variante: 'escuro',
  })
  expect(rotuloMotivoEstoque('perda_nao_registrada')).toBe('Perda não registrada')
})
