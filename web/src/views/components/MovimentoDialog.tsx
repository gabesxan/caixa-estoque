// Camada VIEW (MVC) — Dialogs Radix para Entrada/Saída de estoque e Confirmação de Remoção.

import { useEffect, useState, type FormEvent } from 'react'
import { Dialog } from '@radix-ui/themes'
import type { Produto } from '../../models/contrato'
import { validarCustoOpcional, validarQuantidadeMovimento } from '../../models/estoque'
import type { ResultadoAcaoEstoque } from '../../controllers/useEstoque'
import { MaterialIcon } from './MaterialIcon'

export interface AcaoMovimentoPendente {
  tipo: 'entrada' | 'saida'
  produto: Produto
}

interface MovimentoDialogProps {
  acao: AcaoMovimentoPendente | null
  salvando: boolean
  onFechar: () => void
  onConfirmar: (
    tipo: 'entrada' | 'saida',
    codigo: string,
    quantidade: number,
    custoCentavos?: number,
  ) => Promise<ResultadoAcaoEstoque>
}

export function MovimentoDialog({
  acao,
  salvando,
  onFechar,
  onConfirmar,
}: MovimentoDialogProps) {
  const [custoReais, setCustoReais] = useState('')
  const [quantidadeTexto, setQuantidadeTexto] = useState('1')
  const [erroLocal, setErroLocal] = useState<string | null>(null)

  useEffect(() => {
    if (acao) {
      setCustoReais('')
      setQuantidadeTexto('1')
      setErroLocal(null)
    }
  }, [acao])

  async function handleSubmit(e: FormEvent) {
    e.preventDefault()
    if (!acao) return
    const validacao = validarQuantidadeMovimento(quantidadeTexto)
    if (!validacao.ok) {
      setErroLocal(validacao.erro)
      return
    }
    const custo = validarCustoOpcional(acao.tipo === 'entrada' ? custoReais : '')
    if (!custo.ok) {
      setErroLocal(custo.erro)
      return
    }
    const res = await onConfirmar(
      acao.tipo,
      acao.produto.codigo,
      validacao.dados,
      custo.dados,
    )
    if (res.ok) {
      onFechar()
    } else if (res.erro) {
      setErroLocal(res.erro)
    }
  }

  return (
    <Dialog.Root
      open={acao !== null}
      onOpenChange={(nextOpen) => {
        if (!nextOpen) onFechar()
      }}
    >
      <Dialog.Content
        maxWidth="440px"
        style={{
          border: '2px solid var(--cor-tinta)',
          borderRadius: 'var(--raio-md)',
          backgroundColor: 'var(--cor-card)',
        }}
      >
        <Dialog.Title style={{ margin: 0, fontWeight: 800 }}>
          {acao?.tipo === 'entrada' ? 'Entrada no estoque' : 'Saída do estoque'}
        </Dialog.Title>
        <Dialog.Description size="2" style={{ color: 'var(--cor-tinta-suave)' }}>
          {acao
            ? `${acao.produto.nome} (${acao.produto.codigo}) — atual: ${acao.produto.quantidade} un.`
            : ''}
        </Dialog.Description>

        <form className="dialog-form" onSubmit={handleSubmit} noValidate>
          {erroLocal && (
            <div className="banner-erro" role="alert">
              <MaterialIcon name="error" size={20} />
              <span>{erroLocal}</span>
            </div>
          )}

          <div className="campo-grupo">
            <label htmlFor="mov-quantidade">Quantidade</label>
            <input
              id="mov-quantidade"
              type="text"
              inputMode="numeric"
              className="campo-input-gerente mono-num"
              value={quantidadeTexto}
              onChange={(e) => setQuantidadeTexto(e.target.value)}
              disabled={salvando}
            />
          </div>

          {acao?.tipo === 'entrada' && (
            <div className="campo-grupo">
              <label htmlFor="entrada-custo">Custo desta entrada (R$)</label>
              <input
                id="entrada-custo"
                className="campo-input-gerente mono-num"
                placeholder="Opcional"
                inputMode="decimal"
                aria-describedby="entrada-custo-ajuda"
                value={custoReais}
                onChange={(e) => setCustoReais(e.target.value)}
                disabled={salvando}
              />
              <small id="entrada-custo-ajuda">
                Se preencher, atualiza o custo do produto.
              </small>
            </div>
          )}
          <div className="dialog-rodape">
            <Dialog.Close>
              <button type="button" className="btn-secundario" disabled={salvando}>
                Cancelar
              </button>
            </Dialog.Close>
            <button type="submit" className="btn-novo-produto" disabled={salvando}>
              {salvando
                ? 'Salvando...'
                : acao?.tipo === 'entrada'
                  ? 'Confirmar entrada'
                  : 'Confirmar saída'}
            </button>
          </div>
        </form>
      </Dialog.Content>
    </Dialog.Root>
  )
}

interface ConfirmarRemocaoDialogProps {
  produto: Produto | null
  salvando: boolean
  onFechar: () => void
  onConfirmar: (codigo: string) => Promise<ResultadoAcaoEstoque>
}

export function ConfirmarRemocaoDialog({
  produto,
  salvando,
  onFechar,
  onConfirmar,
}: ConfirmarRemocaoDialogProps) {
  const [erroLocal, setErroLocal] = useState<string | null>(null)

  useEffect(() => {
    if (produto) setErroLocal(null)
  }, [produto])

  async function handleRemover() {
    if (!produto) return
    const res = await onConfirmar(produto.codigo)
    if (res.ok) {
      onFechar()
    } else if (res.erro) {
      setErroLocal(res.erro)
    }
  }

  return (
    <Dialog.Root
      open={produto !== null}
      onOpenChange={(nextOpen) => {
        if (!nextOpen) onFechar()
      }}
    >
      <Dialog.Content
        maxWidth="440px"
        style={{
          border: '2px solid var(--cor-tinta)',
          borderRadius: 'var(--raio-md)',
          backgroundColor: 'var(--cor-card)',
        }}
      >
        <Dialog.Title style={{ margin: 0, fontWeight: 800 }}>
          Remover produto?
        </Dialog.Title>
        <Dialog.Description size="2" style={{ color: 'var(--cor-tinta-suave)' }}>
          {produto
            ? `Tem certeza que deseja remover "${produto.nome}" (${produto.codigo}) do catálogo?`
            : ''}
        </Dialog.Description>

        <div className="dialog-form">
          {erroLocal && (
            <div className="banner-erro" role="alert">
              <MaterialIcon name="error" size={20} />
              <span>{erroLocal}</span>
            </div>
          )}

          <div className="dialog-rodape">
            <Dialog.Close>
              <button type="button" className="btn-secundario" disabled={salvando}>
                Cancelar
              </button>
            </Dialog.Close>
            <button
              type="button"
              className="btn-perigo-discreto"
              style={{
                backgroundColor: 'var(--cor-erro)',
                color: '#ffffff',
                borderColor: 'var(--cor-tinta)',
              }}
              disabled={salvando}
              onClick={() => void handleRemover()}
            >
              <MaterialIcon name="delete" size={18} />
              {salvando ? 'Removendo...' : 'Sim, remover'}
            </button>
          </div>
        </div>
      </Dialog.Content>
    </Dialog.Root>
  )
}
