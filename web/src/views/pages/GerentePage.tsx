import { Vidro } from '../components/Vidro'
import { IndicadorLiquido } from '../components/IndicadorLiquido'
// Camada VIEW (MVC) — Área do Gerente / Estoque (rota /gerente).
// Consome o controller useEstoque() e organiza Resumo, Produtos, Movimentações e Últimas vendas.

import { useRef, useState, type KeyboardEvent } from 'react'
import { Link } from 'react-router-dom'
import { useEstoque } from '../../controllers/useEstoque'
import type { Produto, TipoMovimento } from '../../models/contrato'
import {
  descreverTipoMovimento,
  formatarMargemBruta,
  rotuloMotivoEstoque,
} from '../../models/estoque'
import {
  formatarCentavos,
  formatarDataUnix,
  rotuloFormaPagamento,
} from '../../models/formatadores'
import { AvisoDeGravacao } from '../components/AvisoDeGravacao'
import { InventarioPainel } from '../components/InventarioPainel'
import { MaterialIcon, type MaterialIconName } from '../components/MaterialIcon'
import {
  ConfirmarRemocaoDialog,
  MovimentoDialog,
  type AcaoMovimentoPendente,
} from '../components/MovimentoDialog'
import { ProdutoDialog } from '../components/ProdutoDialog'
import { ResumoPainel } from '../components/ResumoPainel'

type AbaGerente = 'resumo' | 'produtos' | 'inventario' | 'movimentacoes' | 'vendas'

const ORDEM_ABAS: AbaGerente[] = [
  'resumo',
  'produtos',
  'inventario',
  'movimentacoes',
  'vendas',
]

function iconeTipoMovimento(tipo: TipoMovimento): MaterialIconName {
  switch (tipo) {
    case 'cadastro':
      return 'add'
    case 'entrada':
      return 'arrow_upward'
    case 'saida':
      return 'arrow_downward'
    case 'inventario':
      return 'assignment'
    case 'venda':
      return 'shopping_cart'
    case 'remocao':
      return 'delete'
    // Tipos registrados pelo histórico de eventos do caixa (C2).
    case 'pagamento_recusado':
      return 'error'
    case 'pagamento_desistido':
      return 'close'
    // Eventos do atendente (C3): chamado e liberação +18.
    case 'atendente_chamado':
      return 'notifications_active'
    case 'atendente_liberado':
      return 'verified_user'
    case 'cancelamento':
      return 'close'
    case 'item_removido':
      return 'remove'
  }
}

function rotuloMovimentoComMotivo(tipo: TipoMovimento, motivo?: string | null): string {
  const base = descreverTipoMovimento(tipo).rotulo
  if (tipo !== 'saida' && tipo !== 'inventario') return base
  const motivoRotulo = rotuloMotivoEstoque(motivo)
  return motivoRotulo ? `${base} · ${motivoRotulo}` : base
}

export function GerentePage() {
  const estoque = useEstoque()
  const [aba, setAba] = useState<AbaGerente>('resumo')

  function selecionarAba(novaAba: AbaGerente) {
    setAba(novaAba)
    estoque.limparMensagens()
  }

  function handleTeclaAba(e: KeyboardEvent<HTMLElement>) {
    const idx = ORDEM_ABAS.indexOf(aba)
    if (e.key === 'ArrowRight') {
      e.preventDefault()
      selecionarAba(ORDEM_ABAS[(idx + 1) % ORDEM_ABAS.length])
    } else if (e.key === 'ArrowLeft') {
      e.preventDefault()
      selecionarAba(ORDEM_ABAS[(idx - 1 + ORDEM_ABAS.length) % ORDEM_ABAS.length])
    }
  }

  // Estado puramente de apresentação dos modais (Dialogs Radix) e retorno de foco ao fechar.
  const [dialogProdutoAberto, setDialogProdutoAberto] = useState(false)
  const [produtoEdicao, setProdutoEdicao] = useState<Produto | null>(null)
  const [acaoMovimento, setAcaoMovimento] = useState<AcaoMovimentoPendente | null>(null)
  const [produtoRemocao, setProdutoRemocao] = useState<Produto | null>(null)
  const retornoFocoDialogRef = useRef<HTMLElement | null>(null)

  function guardarFocoAtual() {
    if (document.activeElement instanceof HTMLElement) {
      retornoFocoDialogRef.current = document.activeElement
      // Libera o foco antes de o Radix aplicar aria-hidden ao fundo (evita "Blocked aria-hidden ... retained focus").
      document.activeElement.blur()
    }
  }

  function restaurarFocoDialog() {
    const alvo = retornoFocoDialogRef.current
    retornoFocoDialogRef.current = null
    if (alvo) {
      window.requestAnimationFrame(() => alvo.focus())
    }
  }

  function abrirCadastro() {
    guardarFocoAtual()
    setProdutoEdicao(null)
    setDialogProdutoAberto(true)
  }

  function abrirEdicao(produto: Produto) {
    guardarFocoAtual()
    setProdutoEdicao(produto)
    setDialogProdutoAberto(true)
  }

  return (
    <div className="gerente-shell">
      <header className="totem-topo">
        <Vidro />
        <div className="marca-bip">
          <span className="marca-bip-logo">
            <span className="marca-bip-carimbo">Bip!</span>
          </span>
          <span className="marca-bip-sub">Área do Gerente · Estoque</span>
        </div>

        <Link to="/" className="link-gerente">
          <MaterialIcon name="arrow_back" size={18} />
          <span>Voltar ao caixa</span>
        </Link>
      </header>
      <AvisoDeGravacao />

      <main className="gerente-conteudo">
        <h1 className="sr-only">Área do Gerente — Gestão de Estoque Bip!</h1>
        <div className="gerente-barra-abas">
          <nav
            className="abas-lista"
            role="tablist"
            aria-label="Seções do gerente"
            onKeyDown={handleTeclaAba}
          >
            <Vidro />
            <button
              type="button"
              role="tab"
              aria-selected={aba === 'resumo'}
              className={`aba-btn ${aba === 'resumo' ? 'ativa' : ''}`}
              onClick={() => selecionarAba('resumo')}
            >
              {aba === 'resumo' && <IndicadorLiquido grupo="gerente" />}
              <MaterialIcon name="bar_chart" size={20} />
              <span>Resumo</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'produtos'}
              className={`aba-btn ${aba === 'produtos' ? 'ativa' : ''}`}
              onClick={() => selecionarAba('produtos')}
            >
              {aba === 'produtos' && <IndicadorLiquido grupo="gerente" />}
              <MaterialIcon name="inventory_2" size={20} />
              <span>Produtos</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'inventario'}
              className={`aba-btn ${aba === 'inventario' ? 'ativa' : ''}`}
              onClick={() => selecionarAba('inventario')}
            >
              {aba === 'inventario' && <IndicadorLiquido grupo="gerente" />}
              <MaterialIcon name="assignment" size={20} />
              <span>Inventário</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'movimentacoes'}
              className={`aba-btn ${aba === 'movimentacoes' ? 'ativa' : ''}`}
              onClick={() => selecionarAba('movimentacoes')}
            >
              {aba === 'movimentacoes' && <IndicadorLiquido grupo="gerente" />}
              <MaterialIcon name="history" size={20} />
              <span>Movimentações</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'vendas'}
              className={`aba-btn ${aba === 'vendas' ? 'ativa' : ''}`}
              onClick={() => selecionarAba('vendas')}
            >
              {aba === 'vendas' && <IndicadorLiquido grupo="gerente" />}
              <MaterialIcon name="receipt_long" size={20} />
              <span>Últimas vendas</span>
            </button>
          </nav>

          <button
            type="button"
            className="btn-secundario"
            disabled={estoque.carregando}
            onClick={() => void estoque.recarregarTudo()}
          >
            <MaterialIcon name="refresh" size={18} />
            <span>Atualizar</span>
          </button>
        </div>

        <div aria-live="assertive" aria-atomic="true">
          {estoque.erro && aba !== 'inventario' && (
            <div className="banner-erro" role="alert">
              <MaterialIcon name="error" size={22} />
              <span>{estoque.erro}</span>
            </div>
          )}
        </div>

        <div aria-live="polite" aria-atomic="true">
          {estoque.avisoSucesso && (
            <div className="banner-sucesso" role="status">
              <span style={{ display: 'inline-flex', alignItems: 'center', gap: 8 }}>
                <MaterialIcon name="check_circle" size={20} />
                {estoque.avisoSucesso}
              </span>
              <button
                type="button"
                className="btn-acao-tabela"
                aria-label="Fechar aviso"
                onClick={estoque.limparMensagens}
              >
                <MaterialIcon name="close" size={18} />
              </button>
            </div>
          )}
        </div>

        {aba === 'resumo' && (
          <ResumoPainel resumo={estoque.resumo} produtos={estoque.todosProdutosGrafico} />
        )}

        {aba === 'produtos' && (
          <section className="card-painel" aria-label="Catálogo de produtos">
            <div className="barra-filtros">
              <div className="campo-busca-wrap">
                <span className="campo-busca-icone">
                  <MaterialIcon name="search" size={20} />
                </span>
                <input
                  type="text"
                  className="campo-busca-input"
                  aria-label="Buscar produto por nome ou código"
                  placeholder="Buscar por nome ou código..."
                  value={estoque.busca}
                  onChange={(e) => estoque.alterarBusca(e.target.value)}
                />
              </div>

              <button
                type="button"
                aria-pressed={estoque.soEstoqueBaixo}
                className={`btn-filtro-baixo ${estoque.soEstoqueBaixo ? 'ativo' : ''}`}
                onClick={() => estoque.alternarEstoqueBaixo()}
              >
                <MaterialIcon name="warning" size={18} />
                <span>Só estoque baixo</span>
              </button>

              <button type="button" className="btn-novo-produto" onClick={abrirCadastro}>
                <MaterialIcon name="add" size={20} />
                <span>Novo produto</span>
              </button>
            </div>

            {estoque.produtos.length === 0 ? (
              <div className="estado-vazio">
                Nenhum produto encontrado para o filtro atual.
              </div>
            ) : (
              <div className="tabela-wrap">
                <table className="tabela-estoque">
                  <thead>
                    <tr>
                      <th>Código</th>
                      <th>Produto</th>
                      <th>Preço</th>
                      <th>Margem bruta</th>
                      <th>Estoque</th>
                      <th>Ações</th>
                    </tr>
                  </thead>
                  <tbody>
                    {estoque.produtos.map((produto) => (
                      <tr key={produto.codigo}>
                        <td className="mono-num" style={{ fontWeight: 700 }}>
                          {produto.codigo}
                        </td>
                        <td>
                          <span style={{ fontWeight: 700 }}>{produto.nome}</span>
                          {produto.restrito_idade && (
                            <span className="selo-restrito-tabela">
                              <MaterialIcon name="verified_user" size={14} />
                              +18
                            </span>
                          )}
                          {produto.estoque_baixo && (
                            <span className="selo-baixo">
                              <MaterialIcon name="warning" size={14} />
                              Estoque baixo
                            </span>
                          )}
                        </td>
                        <td className="mono-num" style={{ fontWeight: 700 }}>
                          {formatarCentavos(produto.preco_centavos)}
                        </td>
                        <td className="mono-num">
                          {formatarMargemBruta(produto.margem_bp)}
                        </td>
                        <td className="mono-num">
                          <strong>{produto.quantidade}</strong>{' '}
                          <span style={{ color: 'var(--cor-tinta-suave)' }}>
                            / mín. {produto.estoque_minimo}
                          </span>
                        </td>
                        <td>
                          <div className="acoes-linha">
                            <button
                              type="button"
                              className="btn-acao-tabela entrada"
                              aria-label={`Entrada de estoque para ${produto.nome}`}
                              onClick={() => {
                                guardarFocoAtual()
                                setAcaoMovimento({ tipo: 'entrada', produto })
                              }}
                            >
                              <MaterialIcon name="arrow_upward" size={18} />
                              <span>Entrada</span>
                            </button>

                            <button
                              type="button"
                              className="btn-acao-tabela saida"
                              aria-label={`Saída de estoque para ${produto.nome}`}
                              onClick={() => {
                                guardarFocoAtual()
                                setAcaoMovimento({ tipo: 'saida', produto })
                              }}
                            >
                              <MaterialIcon name="arrow_downward" size={18} />
                              <span>Saída</span>
                            </button>

                            <button
                              type="button"
                              className="btn-acao-tabela"
                              aria-label={`Editar ${produto.nome}`}
                              onClick={() => abrirEdicao(produto)}
                            >
                              <MaterialIcon name="edit" size={18} />
                            </button>

                            <button
                              type="button"
                              className="btn-acao-tabela perigo"
                              aria-label={`Remover ${produto.nome}`}
                              onClick={() => {
                                guardarFocoAtual()
                                setProdutoRemocao(produto)
                              }}
                            >
                              <MaterialIcon name="delete" size={18} />
                            </button>
                          </div>
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </section>
        )}

        {aba === 'inventario' && (
          <InventarioPainel
            produtos={estoque.todosProdutosGrafico}
            salvando={estoque.salvando}
            onConfirmar={estoque.confirmarInventario}
          />
        )}

        {aba === 'movimentacoes' && (
          <section className="card-painel" aria-label="Histórico de movimentações">
            <h2 className="painel-titulo">Movimentações recentes</h2>
            {estoque.movimentacoes.length === 0 ? (
              <div className="estado-vazio">Nenhuma movimentação registrada ainda.</div>
            ) : (
              <div className="tabela-wrap">
                <table className="tabela-estoque">
                  <thead>
                    <tr>
                      <th>Tipo</th>
                      <th>Produto</th>
                      <th>Código</th>
                      <th>Quantidade</th>
                      <th>Data</th>
                    </tr>
                  </thead>
                  <tbody>
                    {estoque.movimentacoes.map((mov, idx) => {
                      const desc = descreverTipoMovimento(mov.tipo)
                      const rotulo = rotuloMovimentoComMotivo(mov.tipo, mov.motivo)
                      const temTransicao =
                        mov.tipo === 'inventario' &&
                        mov.saldo_anterior != null &&
                        mov.saldo_novo != null
                      return (
                        <tr key={`${mov.codigo}-${mov.data}-${idx}`}>
                          <td>
                            <span
                              className={`badge-mov ${desc.variante}`}
                              style={{ gap: 5 }}
                            >
                              <MaterialIcon
                                name={iconeTipoMovimento(mov.tipo)}
                                size={15}
                              />
                              <span>{rotulo}</span>
                            </span>
                          </td>
                          <td>
                            <div style={{ fontWeight: 700 }}>{mov.nome}</div>
                            {mov.observacao && (
                              <div className="mov-observacao">{mov.observacao}</div>
                            )}
                          </td>
                          <td className="mono-num">{mov.codigo}</td>
                          <td className="mono-num" style={{ fontWeight: 800 }}>
                            <div>
                              {temTransicao && mov.quantidade > 0
                                ? `+${mov.quantidade}`
                                : mov.quantidade}
                            </div>
                            {temTransicao && (
                              <div className="mov-transicao">
                                de {mov.saldo_anterior} para {mov.saldo_novo}
                              </div>
                            )}
                          </td>
                          <td className="mono-num">{formatarDataUnix(mov.data)}</td>
                        </tr>
                      )
                    })}
                  </tbody>
                </table>
              </div>
            )}
          </section>
        )}

        {aba === 'vendas' && (
          <section className="card-painel" aria-label="Últimas vendas realizadas">
            <h2 className="painel-titulo">Últimas vendas</h2>
            {estoque.vendas.length === 0 ? (
              <div className="estado-vazio">Nenhuma venda registrada ainda.</div>
            ) : (
              <div className="tabela-wrap">
                <table className="tabela-estoque">
                  <thead>
                    <tr>
                      <th>Venda</th>
                      <th>Data</th>
                      <th>Forma</th>
                      <th>Itens</th>
                      <th>Total</th>
                    </tr>
                  </thead>
                  <tbody>
                    {estoque.vendas.map((venda) => (
                      <tr key={venda.id}>
                        <td className="mono-num" style={{ fontWeight: 800 }}>
                          #{String(venda.id).padStart(4, '0')}
                        </td>
                        <td className="mono-num">{formatarDataUnix(venda.data)}</td>
                        <td style={{ fontWeight: 700 }}>
                          {rotuloFormaPagamento(venda.forma)}
                        </td>
                        <td className="mono-num">
                          {venda.itens.reduce((acc, it) => acc + it.quantidade, 0)} un.
                        </td>
                        <td className="mono-num" style={{ fontWeight: 800 }}>
                          {formatarCentavos(venda.total_centavos)}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </section>
        )}
      </main>

      <ProdutoDialog
        aberto={dialogProdutoAberto}
        produtoEdicao={produtoEdicao}
        salvando={estoque.salvando}
        onFechar={() => {
          setDialogProdutoAberto(false)
          restaurarFocoDialog()
        }}
        onCadastrar={estoque.cadastrarProduto}
        onEditar={estoque.editarProduto}
      />

      <MovimentoDialog
        acao={acaoMovimento}
        salvando={estoque.salvando}
        onFechar={() => {
          setAcaoMovimento(null)
          restaurarFocoDialog()
        }}
        onConfirmarEntrada={estoque.darEntrada}
        onConfirmarSaida={estoque.darSaida}
      />

      <ConfirmarRemocaoDialog
        produto={produtoRemocao}
        salvando={estoque.salvando}
        onFechar={() => {
          setProdutoRemocao(null)
          restaurarFocoDialog()
        }}
        onConfirmar={estoque.excluirProduto}
      />
    </div>
  )
}
