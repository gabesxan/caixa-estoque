import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Dialog Radix para cadastrar ou editar um produto.
// Toda validação e conversão de preço (reais -> centavos) vem do Model (src/models/estoque.ts).

import { useEffect, useRef, useState, type FormEvent } from 'react'
import { Dialog } from '@radix-ui/themes'
import type {
  DadosCadastroProduto,
  DadosEdicaoProduto,
  Produto,
} from '../../models/contrato'
import {
  formatarCentavosParaInput,
  validarCadastroProduto,
  validarEdicaoProduto,
} from '../../models/estoque'
import type { ResultadoAcaoEstoque } from '../../controllers/useEstoque'
import { MaterialIcon } from './MaterialIcon'

interface ProdutoDialogProps {
  aberto: boolean
  produtoEdicao: Produto | null
  salvando: boolean
  onFechar: () => void
  onCadastrar: (dados: DadosCadastroProduto) => Promise<ResultadoAcaoEstoque>
  onEditar: (codigo: string, dados: DadosEdicaoProduto) => Promise<ResultadoAcaoEstoque>
}

export function ProdutoDialog({
  aberto,
  produtoEdicao,
  salvando,
  onFechar,
  onCadastrar,
  onEditar,
}: ProdutoDialogProps) {
  const modoEdicao = produtoEdicao !== null
  const [codigo, setCodigo] = useState('')
  const [nome, setNome] = useState('')
  const [precoReais, setPrecoReais] = useState('')
  const [custoReais, setCustoReais] = useState('')
  const [quantidade, setQuantidade] = useState('0')
  const [estoqueMinimo, setEstoqueMinimo] = useState('5')
  const [restritoIdade, setRestritoIdade] = useState(false)
  const [erroLocal, setErroLocal] = useState<string | null>(null)
  const codigoInputRef = useRef<HTMLInputElement | null>(null)
  const nomeInputRef = useRef<HTMLInputElement | null>(null)

  useEffect(() => {
    if (!aberto) return
    setErroLocal(null)
    setCustoReais(
      produtoEdicao?.custo_centavos
        ? formatarCentavosParaInput(produtoEdicao.custo_centavos)
        : '',
    )
    setRestritoIdade(Boolean(produtoEdicao?.restrito_idade))
    if (produtoEdicao) {
      setCodigo(produtoEdicao.codigo)
      setNome(produtoEdicao.nome)
      setPrecoReais(formatarCentavosParaInput(produtoEdicao.preco_centavos))
      setQuantidade(String(produtoEdicao.quantidade))
      setEstoqueMinimo(String(produtoEdicao.estoque_minimo))
    } else {
      setCodigo('')
      setNome('')
      setPrecoReais('')
      setQuantidade('0')
      setEstoqueMinimo('5')
    }
  }, [aberto, produtoEdicao])

  async function handleSubmit(e: FormEvent) {
    e.preventDefault()
    setErroLocal(null)

    if (modoEdicao && produtoEdicao) {
      const validacao = validarEdicaoProduto({
        nome,
        precoReais,
        estoqueMinimo,
        custoReais,
        restritoIdade,
      })
      if (!validacao.ok) {
        setErroLocal(validacao.erro)
        return
      }
      if (validacao.dados.custo_centavos === produtoEdicao.custo_centavos)
        delete validacao.dados.custo_centavos
      const res = await onEditar(produtoEdicao.codigo, validacao.dados)
      if (res.ok) {
        onFechar()
      } else if (res.erro) {
        setErroLocal(res.erro)
      }
      return
    }

    const validacao = validarCadastroProduto({
      codigo,
      nome,
      precoReais,
      custoReais,
      quantidade,
      estoqueMinimo,
      restritoIdade,
    })
    if (!validacao.ok) {
      setErroLocal(validacao.erro)
      return
    }
    const res = await onCadastrar(validacao.dados)
    if (res.ok) {
      onFechar()
    } else if (res.erro) {
      setErroLocal(res.erro)
    }
  }

  return (
    <Dialog.Root
      open={aberto}
      onOpenChange={(nextOpen) => {
        if (!nextOpen) onFechar()
      }}
    >
      <Dialog.Content
        maxWidth="520px"
        className="dialog-vidro"
        onOpenAutoFocus={(e) => {
          e.preventDefault()
          const alvo = modoEdicao ? nomeInputRef.current : codigoInputRef.current
          alvo?.focus()
        }}
      >
        <Vidro />
        <Dialog.Title style={{ margin: 0, fontWeight: 800 }}>
          {modoEdicao ? 'Editar produto' : 'Novo produto'}
        </Dialog.Title>
        <Dialog.Description size="2" style={{ color: 'var(--cor-tinta-suave)' }}>
          {modoEdicao
            ? `Atualize os dados de ${produtoEdicao.codigo}. Para ajustar estoque, use Entrada ou Saída.`
            : 'Preencha os dados do item. O preço em reais é convertido para centavos automaticamente.'}
        </Dialog.Description>

        <form className="dialog-form" onSubmit={handleSubmit} noValidate>
          {erroLocal && (
            <div className="banner-erro" role="alert">
              <MaterialIcon name="error" size={20} />
              <span>{erroLocal}</span>
            </div>
          )}

          <div className="campo-grupo">
            <label htmlFor="prod-codigo">Código de barras</label>
            <input
              ref={codigoInputRef}
              id="prod-codigo"
              type="text"
              className="campo-input-gerente mono-num"
              placeholder="Ex.: 7891000100103"
              value={codigo}
              onChange={(e) => setCodigo(e.target.value)}
              disabled={modoEdicao || salvando}
            />
          </div>

          <div className="campo-grupo">
            <label htmlFor="prod-nome">Nome do produto</label>
            <input
              ref={nomeInputRef}
              id="prod-nome"
              type="text"
              className="campo-input-gerente"
              placeholder="Ex.: Água mineral 500ml"
              value={nome}
              onChange={(e) => setNome(e.target.value)}
              disabled={salvando}
            />
          </div>

          <div className="campo-duplo">
            <div className="campo-grupo">
              <label htmlFor="prod-preco">Preço (R$)</label>
              <input
                id="prod-preco"
                type="text"
                inputMode="decimal"
                className="campo-input-gerente mono-num"
                placeholder="Ex.: 4,99"
                value={precoReais}
                onChange={(e) => setPrecoReais(e.target.value)}
                disabled={salvando}
              />
            </div>

            <div className="campo-grupo">
              <label htmlFor="prod-minimo">Estoque mínimo</label>
              <input
                id="prod-minimo"
                type="text"
                inputMode="numeric"
                className="campo-input-gerente mono-num"
                value={estoqueMinimo}
                onChange={(e) => setEstoqueMinimo(e.target.value)}
                disabled={salvando}
              />
            </div>
          </div>

          {modoEdicao ? (
            <div className="campo-grupo">
              <label htmlFor="prod-custo">Custo unitário (R$)</label>
              <input
                id="prod-custo"
                className="campo-input-gerente mono-num"
                inputMode="decimal"
                value={custoReais}
                onChange={(e) => setCustoReais(e.target.value)}
                placeholder="Opcional · Ex.: 3,20"
                disabled={salvando}
              />
            </div>
          ) : (
            <div className="campo-duplo">
              <div className="campo-grupo">
                <label htmlFor="prod-custo">Custo unitário (R$)</label>
                <input
                  id="prod-custo"
                  className="campo-input-gerente mono-num"
                  inputMode="decimal"
                  value={custoReais}
                  onChange={(e) => setCustoReais(e.target.value)}
                  placeholder="Opcional · Ex.: 3,20"
                  disabled={salvando}
                />
              </div>

              <div className="campo-grupo">
                <label htmlFor="prod-qtd">Quantidade inicial</label>
                <input
                  id="prod-qtd"
                  type="text"
                  inputMode="numeric"
                  className="campo-input-gerente mono-num"
                  value={quantidade}
                  onChange={(e) => setQuantidade(e.target.value)}
                  disabled={salvando}
                />
              </div>
            </div>
          )}

          <label className="campo-checkbox" htmlFor="prod-restrito-idade">
            <input
              id="prod-restrito-idade"
              type="checkbox"
              checked={restritoIdade}
              onChange={(e) => setRestritoIdade(e.target.checked)}
              disabled={salvando}
            />
            <span>Produto +18 (exige conferência do atendente)</span>
          </label>

          <div className="dialog-rodape">
            <Dialog.Close>
              <button type="button" className="btn-secundario" disabled={salvando}>
                Cancelar
              </button>
            </Dialog.Close>
            <button type="submit" className="btn-novo-produto" disabled={salvando}>
              <MaterialIcon name="check_circle" size={20} />
              {salvando ? 'Salvando...' : modoEdicao ? 'Salvar alterações' : 'Cadastrar'}
            </button>
          </div>
        </form>
      </Dialog.Content>
    </Dialog.Root>
  )
}
