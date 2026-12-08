// Camada VIEW (MVC) — Dialogs Radix para Entrada/Saída de estoque e Confirmação de Remoção.

import { useEffect, useState, type FormEvent } from 'react'
import { Dialog } from '@radix-ui/themes'
import type { MotivoSaida, Produto } from '../../models/contrato'
import {
  OPCOES_MOTIVO_SAIDA,
  validarCustoOpcional,
  validarQuantidadeMovimento,
  validarSaidaEstoque,
} from '../../models/estoque'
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
  onConfirmarEntrada: (
    codigo: string,
    quantidade: number,
    custoCentavos?: number,
  ) => Promise<ResultadoAcaoEstoque>
  onConfirmarSaida: (
    codigo: string,
    quantidade: number,
    motivo: MotivoSaida,
    observacao?: string,
  ) => Promise<ResultadoAcaoEstoque>
}

export function MovimentoDialog({
  acao,
  salvando,
  onFechar,
  onConfirmarEntrada,
  onConfirmarSaida,
}: MovimentoDialogProps) {
  const [custoReais, setCustoReais] = useState('')
  const [quantidadeTexto, setQuantidadeTexto] = useState('1')
  const [motivoSaida, setMotivoSaida] = useState('')
  const [observacaoSaida, setObservacaoSaida] = useState('')
  const [erroLocal, setErroLocal] = useState<string | null>(null)

  useEffect(() => {
    if (acao) {
      setCustoReais('')
      setQuantidadeTexto('1')
      setMotivoSaida('')
      setObservacaoSaida('')
      setErroLocal(null)
    }
  }, [acao])

  const ehSaida = acao?.tipo === 'saida'
  const botaoDesabilitado = salvando || (ehSaida && !motivoSaida)

  async function handleSubmit(e: FormEvent) {
    e.preventDefault()
    if (!acao) return

    if (acao.tipo === 'saida') {
      const validacao = validarSaidaEstoque({
        quantidade: quantidadeTexto,
        motivo: motivoSaida,
        observacao: observacaoSaida,
      })
      if (!validacao.ok) {
        setErroLocal(validacao.erro)
        return
      }
      const res = await onConfirmarSaida(
        acao.produto.codigo,
        validacao.dados.quantidade,
        validacao.dados.motivo,
        validacao.dados.observacao,
      )
      if (res.ok) {
        onFechar()
      } else if (res.erro) {
        setErroLocal(res.erro)
      }
      return
    }

    const validacao = validarQuantidadeMovimento(quantidadeTexto)
    if (!validacao.ok) {
      setErroLocal(validacao.erro)
      return
    }
    const custo = validarCustoOpcional(custoReais)
    if (!custo.ok) {
      setErroLocal(custo.erro)
      return
    }
    const res = await onConfirmarEntrada(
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

          {acao?.tipo === 'entrada' ? (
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
          ) : (
            <>
              <div className="campo-grupo">
                <label htmlFor="saida-motivo">Motivo da saída</label>
                <select
                  id="saida-motivo"
                  className="campo-select-gerente"
                  value={motivoSaida}
                  onChange={(e) => {
                    setMotivoSaida(e.target.value)
                    setErroLocal(null)
                  }}
                  disabled={salvando}
                >
                  <option value="">Selecione o motivo...</option>
                  {OPCOES_MOTIVO_SAIDA.map((op) => (
                    <option key={op.valor} value={op.valor}>
                      {op.rotulo}
                    </option>
                  ))}
                </select>
              </div>

              <div className="campo-grupo">
                <label htmlFor="saida-observacao">Observação</label>
                <input
                  id="saida-observacao"
                  type="text"
                  maxLength={100}
                  className="campo-input-gerente"
                  placeholder="Opcional · recomendada quando o motivo for Outro"
                  aria-describedby="saida-obs-ajuda"
                  value={observacaoSaida}
                  onChange={(e) => setObservacaoSaida(e.target.value)}
                  disabled={salvando}
                />
                <small id="saida-obs-ajuda">
                  {motivoSaida === 'outro'
                    ? 'Recomendada em Outro (até 100 bytes, sem ponto e vírgula).'
                    : 'Opcional (até 100 bytes, sem ponto e vírgula).'}
                </small>
              </div>
            </>
          )}
          <div className="dialog-rodape">
            <Dialog.Close>
              <button type="button" className="btn-secundario" disabled={salvando}>
                Cancelar
              </button>
            </Dialog.Close>
            <button
              type="submit"
              className="btn-novo-produto"
              disabled={botaoDesabilitado}
            >
              {salvando
                ? 'Salvando...'
                : ehSaida
                  ? 'Registrar saída'
                  : 'Confirmar entrada'}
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
