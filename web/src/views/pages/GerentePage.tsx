// Camada VIEW (MVC) — Área do Gerente / Estoque (rota /gerente).
// Consome o controller useEstoque() e organiza Resumo, Produtos, Movimentações e Últimas vendas.

import { useState } from 'react'
import { Link } from 'react-router-dom'
import { useEstoque } from '../../controllers/useEstoque'
import type { Produto } from '../../models/contrato'
import { descreverTipoMovimento } from '../../models/estoque'
import {
  formatarCentavos,
  formatarDataUnix,
  rotuloFormaPagamento,
} from '../../models/formatadores'
import { MaterialIcon } from '../components/MaterialIcon'
import {
  ConfirmarRemocaoDialog,
  MovimentoDialog,
  type AcaoMovimentoPendente,
} from '../components/MovimentoDialog'
import { ProdutoDialog } from '../components/ProdutoDialog'
import { ResumoPainel } from '../components/ResumoPainel'

type AbaGerente = 'resumo' | 'produtos' | 'movimentacoes' | 'vendas'

export function GerentePage() {
  const estoque = useEstoque()
  const [aba, setAba] = useState<AbaGerente>('resumo')

  // Estado puramente de apresentação dos modais (Dialogs Radix)
  const [dialogProdutoAberto, setDialogProdutoAberto] = useState(false)
  const [produtoEdicao, setProdutoEdicao] = useState<Produto | null>(null)
  const [acaoMovimento, setAcaoMovimento] = useState<AcaoMovimentoPendente | null>(null)
  const [produtoRemocao, setProdutoRemocao] = useState<Produto | null>(null)

  function abrirCadastro() {
    setProdutoEdicao(null)
    setDialogProdutoAberto(true)
  }

  function abrirEdicao(produto: Produto) {
    setProdutoEdicao(produto)
    setDialogProdutoAberto(true)
  }

  return (
    <div className="gerente-shell">
      <header className="totem-topo">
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

      <main className="gerente-conteudo">
        <div className="gerente-barra-abas">
          <nav className="abas-lista" role="tablist" aria-label="Seções do gerente">
            <button
              type="button"
              role="tab"
              aria-selected={aba === 'resumo'}
              className={`aba-btn ${aba === 'resumo' ? 'ativa' : ''}`}
              onClick={() => setAba('resumo')}
            >
              <MaterialIcon name="bar_chart" size={20} />
              <span>Resumo</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'produtos'}
              className={`aba-btn ${aba === 'produtos' ? 'ativa' : ''}`}
              onClick={() => setAba('produtos')}
            >
              <MaterialIcon name="inventory_2" size={20} />
              <span>Produtos</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'movimentacoes'}
              className={`aba-btn ${aba === 'movimentacoes' ? 'ativa' : ''}`}
              onClick={() => setAba('movimentacoes')}
            >
              <MaterialIcon name="history" size={20} />
              <span>Movimentações</span>
            </button>

            <button
              type="button"
              role="tab"
              aria-selected={aba === 'vendas'}
              className={`aba-btn ${aba === 'vendas' ? 'ativa' : ''}`}
              onClick={() => setAba('vendas')}
            >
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

        {estoque.erro && (
          <div className="banner-erro" role="alert">
            <MaterialIcon name="error" size={22} />
            <span>{estoque.erro}</span>
          </div>
        )}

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

        {aba === 'resumo' && (
          <ResumoPainel
            resumo={estoque.resumo}
            produtos={estoque.todosProdutosGrafico}
          />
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

              <button
                type="button"
                className="btn-novo-produto"
                onClick={abrirCadastro}
              >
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
                              onClick={() =>
                                setAcaoMovimento({ tipo: 'entrada', produto })
                              }
                            >
                              <MaterialIcon name="arrow_upward" size={18} />
                              <span>Entrada</span>
                            </button>

                            <button
                              type="button"
                              className="btn-acao-tabela saida"
                              aria-label={`Saída de estoque para ${produto.nome}`}
                              onClick={() =>
                                setAcaoMovimento({ tipo: 'saida', produto })
                              }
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
                              onClick={() => setProdutoRemocao(produto)}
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
                      return (
                        <tr key={`${mov.codigo}-${mov.data}-${idx}`}>
                          <td>
                            <span className={`badge-mov ${desc.variante}`}>
                              {desc.rotulo}
                            </span>
                          </td>
                          <td style={{ fontWeight: 700 }}>{mov.nome}</td>
                          <td className="mono-num">{mov.codigo}</td>
                          <td className="mono-num" style={{ fontWeight: 800 }}>
                            {mov.quantidade}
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
        onFechar={() => setDialogProdutoAberto(false)}
        onCadastrar={estoque.cadastrarProduto}
        onEditar={estoque.editarProduto}
      />

      <MovimentoDialog
        acao={acaoMovimento}
        salvando={estoque.salvando}
        onFechar={() => setAcaoMovimento(null)}
        onConfirmar={(tipo, codigo, qtd) =>
          tipo === 'entrada'
            ? estoque.darEntrada(codigo, qtd)
            : estoque.darSaida(codigo, qtd)
        }
      />

      <ConfirmarRemocaoDialog
        produto={produtoRemocao}
        salvando={estoque.salvando}
        onFechar={() => setProdutoRemocao(null)}
        onConfirmar={estoque.excluirProduto}
      />
    </div>
  )
}
