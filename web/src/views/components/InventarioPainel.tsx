// Camada VIEW (MVC) — Aba Inventário físico do Gerente (E1 / Direção Visual V2).
// Permite conferir todos ou itens selecionados, mostra diferenças em linguagem neutra
// ("Bateu", "Sobra (+N)", "Diferença (-N)") e exibe card fixo após o registro.

import { useEffect, useMemo, useRef, useState, type FormEvent } from 'react'
import type { ResultadoAcaoInventario } from '../../controllers/useEstoque'
import type { DadosInventario, Produto, ResultadoInventario } from '../../models/contrato'
import {
  OPCOES_MOTIVO_INVENTARIO,
  descreverDiferencaInventario,
  rotuloMotivoEstoque,
  validarInventario,
} from '../../models/estoque'
import { MaterialIcon } from './MaterialIcon'

interface InventarioPainelProps {
  produtos: Produto[]
  salvando: boolean
  onConfirmar: (dados: DadosInventario) => Promise<ResultadoAcaoInventario>
}

export function InventarioPainel({
  produtos,
  salvando,
  onConfirmar,
}: InventarioPainelProps) {
  const [filtroModo, setFiltroModo] = useState<'todos' | 'selecionados'>('todos')
  const [buscaLocal, setBuscaLocal] = useState('')
  const [selecionados, setSelecionados] = useState<Set<string>>(() => new Set())
  const [contagens, setContagens] = useState<Record<string, string>>({})
  const [motivo, setMotivo] = useState('')
  const [observacao, setObservacao] = useState('')
  const [erroLocal, setErroLocal] = useState<string | null>(null)
  const [resultado, setResultado] = useState<ResultadoInventario | null>(null)

  const tituloResultadoRef = useRef<HTMLHeadingElement>(null)

  useEffect(() => {
    if (resultado) {
      tituloResultadoRef.current?.focus()
    }
  }, [resultado])

  const produtosFiltrados = useMemo(() => {
    const termo = buscaLocal.trim().toLowerCase()
    return produtos.filter((p) => {
      if (filtroModo === 'selecionados' && !selecionados.has(p.codigo)) return false
      if (!termo) return true
      return (
        p.nome.toLowerCase().includes(termo) || p.codigo.toLowerCase().includes(termo)
      )
    })
  }, [buscaLocal, filtroModo, produtos, selecionados])

  const contagensNoEscopo = useMemo(() => {
    const mapa: Record<string, string> = {}
    for (const p of produtos) {
      if (filtroModo === 'selecionados' && !selecionados.has(p.codigo)) continue
      const valor = contagens[p.codigo]
      if (valor && valor.trim()) {
        mapa[p.codigo] = valor
      }
    }
    return mapa
  }, [contagens, filtroModo, produtos, selecionados])

  const totalComContagem = Object.keys(contagensNoEscopo).length

  function alternarSelecao(codigo: string) {
    setSelecionados((atual) => {
      const proximo = new Set(atual)
      if (proximo.has(codigo)) {
        proximo.delete(codigo)
      } else {
        proximo.add(codigo)
      }
      return proximo
    })
  }

  function atualizarContagem(codigo: string, valor: string) {
    setContagens((atual) => ({ ...atual, [codigo]: valor }))
    setErroLocal(null)
  }

  function iniciarNovaConferencia() {
    setResultado(null)
    setContagens({})
    setSelecionados(new Set())
    setFiltroModo('todos')
    setBuscaLocal('')
    setMotivo('')
    setObservacao('')
    setErroLocal(null)
  }

  async function handleSubmit(e: FormEvent) {
    e.preventDefault()
    setErroLocal(null)

    const validacao = validarInventario(contagensNoEscopo, motivo, observacao)
    if (!validacao.ok) {
      setErroLocal(validacao.erro)
      return
    }

    const res = await onConfirmar(validacao.dados)
    if (res.ok && res.inventario) {
      setResultado(res.inventario)
      return
    }
    if (res.erro) {
      setErroLocal(res.erro)
    }
  }

  if (resultado) {
    const rotuloMotivo = rotuloMotivoEstoque(resultado.motivo) ?? resultado.motivo
    return (
      <section className="card-painel" aria-label="Resultado do inventário">
        <div className="card-resultado-inventario" role="status" aria-live="polite">
          <div className="resultado-inventario-topo">
            <div>
              <h2
                ref={tituloResultadoRef}
                tabIndex={-1}
                className="resultado-inventario-titulo"
              >
                <MaterialIcon name="assignment" size={22} />
                <span>
                  Inventário registrado! · {resultado.conferidos}{' '}
                  {resultado.conferidos === 1 ? 'conferido' : 'conferidos'} ·{' '}
                  {resultado.ajustados}{' '}
                  {resultado.ajustados === 1 ? 'ajustado' : 'ajustados'}
                </span>
              </h2>
              <p className="resultado-inventario-meta">
                Motivo: <strong>{rotuloMotivo}</strong>
                {resultado.observacao ? ` · ${resultado.observacao}` : ''}
              </p>
            </div>

            <button
              type="button"
              className="btn-novo-produto"
              onClick={iniciarNovaConferencia}
            >
              <MaterialIcon name="refresh" size={18} />
              <span>Nova conferência</span>
            </button>
          </div>

          <ul className="lista-resultado-inventario">
            {resultado.itens.map((item) => {
              const info = descreverDiferencaInventario(
                item.saldo_anterior,
                String(item.contagem),
              )
              return (
                <li key={item.codigo} className="item-resultado-inventario">
                  <div>
                    <div style={{ fontWeight: 700 }}>{item.nome}</div>
                    <div className="mov-transicao mono-num">
                      {item.codigo} · de {item.saldo_anterior} para {item.contagem} ·{' '}
                      {rotuloMotivo}
                    </div>
                  </div>
                  {info && info.valida && (
                    <span className={`badge-diff ${info.variante}`}>
                      <MaterialIcon
                        name={
                          info.variante === 'bateu'
                            ? 'check_circle'
                            : info.variante === 'sobra'
                              ? 'arrow_upward'
                              : 'arrow_downward'
                        }
                        size={14}
                      />
                      <span>{info.rotulo}</span>
                    </span>
                  )}
                </li>
              )
            })}
          </ul>
        </div>
      </section>
    )
  }

  return (
    <section className="card-painel" aria-label="Inventário físico de estoque">
      <div className="painel-cabecalho">
        <div>
          <h2 className="painel-titulo">Inventário físico</h2>
          <p className="inventario-subtitulo">
            Divergências servem apenas para acertar o saldo da prateleira.
          </p>
        </div>
      </div>

      <div className="inventario-barra">
        <div
          className="inventario-filtros-rapidos"
          role="group"
          aria-label="Filtro rápido"
        >
          <button
            type="button"
            aria-pressed={filtroModo === 'todos'}
            className={`btn-filtro-baixo ${filtroModo === 'todos' ? 'ativo-escuro' : ''}`}
            onClick={() => setFiltroModo('todos')}
          >
            <span>Todos ({produtos.length})</span>
          </button>

          <button
            type="button"
            aria-pressed={filtroModo === 'selecionados'}
            className={`btn-filtro-baixo ${filtroModo === 'selecionados' ? 'ativo-escuro' : ''}`}
            onClick={() => setFiltroModo('selecionados')}
          >
            <span>Selecionados ({selecionados.size})</span>
          </button>

          {selecionados.size > 0 && (
            <button
              type="button"
              className="btn-acao-tabela"
              onClick={() => {
                setSelecionados(new Set())
                if (filtroModo === 'selecionados') setFiltroModo('todos')
              }}
            >
              <span>Limpar seleção</span>
            </button>
          )}
        </div>

        <div className="campo-busca-wrap">
          <span className="campo-busca-icone">
            <MaterialIcon name="search" size={20} />
          </span>
          <input
            type="text"
            className="campo-busca-input"
            aria-label="Filtrar produtos no inventário"
            placeholder="Filtrar por nome ou código..."
            value={buscaLocal}
            onChange={(e) => setBuscaLocal(e.target.value)}
          />
        </div>
      </div>

      <form onSubmit={handleSubmit} noValidate>
        {produtosFiltrados.length === 0 ? (
          <div className="estado-vazio">
            {filtroModo === 'selecionados' && selecionados.size === 0
              ? 'Marque produtos na lista "Todos" para conferir apenas um grupo.'
              : 'Nenhum produto encontrado para o filtro atual.'}
          </div>
        ) : (
          <div className="tabela-wrap">
            <table className="tabela-estoque tabela-inventario">
              <thead>
                <tr>
                  <th style={{ width: 52 }}>Sel.</th>
                  <th>Produto</th>
                  <th>No sistema</th>
                  <th>Contagem física</th>
                  <th>Diferença</th>
                </tr>
              </thead>
              <tbody>
                {produtosFiltrados.map((produto) => {
                  const textoContagem = contagens[produto.codigo] ?? ''
                  const diff = descreverDiferencaInventario(
                    produto.quantidade,
                    textoContagem,
                  )
                  const marcado = selecionados.has(produto.codigo)
                  return (
                    <tr key={produto.codigo}>
                      <td>
                        <input
                          type="checkbox"
                          className="checkbox-inventario"
                          checked={marcado}
                          aria-label={`Selecionar ${produto.nome} para conferência`}
                          onChange={() => alternarSelecao(produto.codigo)}
                          disabled={salvando}
                        />
                      </td>
                      <td>
                        <div style={{ fontWeight: 700 }}>{produto.nome}</div>
                        <div className="mov-transicao mono-num">{produto.codigo}</div>
                      </td>
                      <td className="mono-num" style={{ fontWeight: 700 }}>
                        {produto.quantidade}
                      </td>
                      <td>
                        <input
                          type="text"
                          inputMode="numeric"
                          className={`campo-contagem mono-num ${diff && !diff.valida ? 'tem-erro' : ''}`}
                          aria-label={`Contagem física de ${produto.nome}`}
                          placeholder="—"
                          value={textoContagem}
                          onChange={(e) =>
                            atualizarContagem(produto.codigo, e.target.value)
                          }
                          disabled={salvando}
                        />
                      </td>
                      <td>
                        {diff === null ? (
                          <span className="mov-transicao">Aguardando contagem</span>
                        ) : !diff.valida ? (
                          <span className="mov-transicao" style={{ fontWeight: 700 }}>
                            {diff.erro}
                          </span>
                        ) : (
                          <span className={`badge-diff ${diff.variante}`}>
                            <MaterialIcon
                              name={
                                diff.variante === 'bateu'
                                  ? 'check_circle'
                                  : diff.variante === 'sobra'
                                    ? 'arrow_upward'
                                    : 'arrow_downward'
                              }
                              size={14}
                            />
                            <span>{diff.rotulo}</span>
                          </span>
                        )}
                      </td>
                    </tr>
                  )
                })}
              </tbody>
            </table>
          </div>
        )}

        <div className="inventario-rodape-fixo">
          <div aria-live="assertive" aria-atomic="true">
            {erroLocal && (
              <div className="banner-erro" role="alert">
                <MaterialIcon name="error" size={20} />
                <span>{erroLocal}</span>
              </div>
            )}
          </div>

          <div className="inventario-rodape-campos">
            <div className="campo-grupo">
              <label htmlFor="inv-motivo">Motivo do ajuste</label>
              <select
                id="inv-motivo"
                className="campo-select-gerente"
                value={motivo}
                onChange={(e) => {
                  setMotivo(e.target.value)
                  setErroLocal(null)
                }}
                disabled={salvando}
              >
                <option value="">Selecione o motivo...</option>
                {OPCOES_MOTIVO_INVENTARIO.map((op) => (
                  <option key={op.valor} value={op.valor}>
                    {op.rotulo}
                  </option>
                ))}
              </select>
            </div>

            <div className="campo-grupo">
              <label htmlFor="inv-observacao">Observação</label>
              <input
                id="inv-observacao"
                type="text"
                maxLength={100}
                className="campo-input-gerente"
                placeholder="Opcional · até 100 bytes"
                value={observacao}
                onChange={(e) => {
                  setObservacao(e.target.value)
                  setErroLocal(null)
                }}
                disabled={salvando}
              />
            </div>

            <div className="inventario-rodape-acao">
              <span className="inventario-contagem-resumo mono-num">
                {totalComContagem} {totalComContagem === 1 ? 'item' : 'itens'} com
                contagem
              </span>
              <button
                type="submit"
                className="btn-novo-produto"
                disabled={salvando || !motivo || totalComContagem === 0}
              >
                <MaterialIcon name="check_circle" size={20} />
                <span>{salvando ? 'Registrando...' : 'Confirmar inventário'}</span>
              </button>
            </div>
          </div>
        </div>
      </form>
    </section>
  )
}
