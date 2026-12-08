import { Vidro } from '../components/Vidro'
// Camada VIEW (MVC) — Página principal do Totem de Autoatendimento (rota /).
// Consome o controller useCaixa() e alterna entre início, passando compras, pagamento e recibo.

import { useEffect, useRef, type FormEvent } from 'react'
import { Link } from 'react-router-dom'
import { motion, useAnimate, useReducedMotion } from 'motion/react'
import { useCaixa } from '../../controllers/useCaixa'
import { useFila } from '../../controllers/useFila'
import { formatarCentavos } from '../../models/formatadores'
import { CarrinhoRecibo } from '../components/CarrinhoRecibo'
import { AvisoDeGravacao } from '../components/AvisoDeGravacao'
import { MaterialIcon } from '../components/MaterialIcon'
import { PainelPagamento } from '../components/PainelPagamento'
import { ReciboVenda } from '../components/ReciboVenda'
import { TecladoNumerico } from '../components/TecladoNumerico'

import { EstadoPagamento } from '../components/EstadoPagamento'
import { AtendenteOverlay } from '../components/AtendenteOverlay'
import { FilaPainel } from '../components/FilaPainel'

export function TotemPage() {
  const reduzirMovimento = useReducedMotion()
  const caixa = useCaixa()
  const fila = useFila()
  const botaoInicioRef = useRef<HTMLButtonElement>(null)
  const campoCodigoRef = useRef<HTMLInputElement>(null)
  const [linhaCodigoScope, animarLinhaCodigo] = useAnimate<HTMLDivElement>()

  // Com cliente chamado da fila, pula a tela de abertura e vai direto para o caixa.
  const temCliente = fila.atendendo !== null
  const { etapa, iniciarCompra } = caixa
  useEffect(() => {
    if (etapa === 'inicio' && temCliente) iniciarCompra()
  }, [etapa, temCliente, iniciarCompra])

  // Move o foco para o botão inicial ao abrir ou voltar para o início (ex.: após Nova compra).
  useEffect(() => {
    if (caixa.etapa === 'inicio') {
      botaoInicioRef.current?.focus()
    }
  }, [caixa.etapa])

  // Mantém o foco pronto para o leitor de código de barras após cada bip (válido ou inválido).
  useEffect(() => {
    if (caixa.etapa === 'passando' && !caixa.carregando) {
      campoCodigoRef.current?.focus()
    }
  }, [caixa.etapa, caixa.carregando, caixa.ultimoBip?.id, caixa.erro?.id])

  // Microinteração 2: erro faz shake ±6 px no campo sem desmontar o input (preserva o foco).
  useEffect(() => {
    if (reduzirMovimento || !caixa.erro || !linhaCodigoScope.current) return
    void animarLinhaCodigo(
      linhaCodigoScope.current,
      { x: [0, -6, 6, -6, 6, 0] },
      { duration: 0.28 },
    )
  }, [reduzirMovimento, caixa.erro, animarLinhaCodigo, linhaCodigoScope])

  function handleSubmitCodigo(e: FormEvent) {
    e.preventDefault()
    void caixa.biparCodigo()
  }

  return (
    <div className="totem-shell">
      <header className="totem-topo">
        <Vidro />
        <div className="marca-bip">
          <span className="marca-bip-logo">
            <span className="marca-bip-carimbo">Bip!</span>
          </span>
          <span className="marca-bip-sub">Caixa &amp; Estoque</span>
        </div>

        <nav className="acoes-demo" aria-label="Ações do totem">
          <button
            className="btn-secundario"
            disabled={caixa.carregando}
            onClick={() => void caixa.chamarAtendente('ajuda')}
          >
            <MaterialIcon name="notifications_active" size={20} />
            Chamar atendente
          </button>
          <Link to="/gerente" className="link-gerente" aria-label="Área do gerente">
            <MaterialIcon name="inventory_2" size={18} />
            <span>Gerente</span>
          </Link>
        </nav>
      </header>
      <AvisoDeGravacao />
      <FilaPainel fila={fila} compacto={caixa.etapa !== 'inicio'} />
      {caixa.carrinho.atendimento && (
        <AtendenteOverlay
          atendimento={caixa.carrinho.atendimento}
          carregando={caixa.carregando}
          erro={caixa.erro?.mensagem}
          onConfirmarLiberacao={() => void caixa.liberarAtendente()}
        />
      )}
      {(caixa.etapa === 'inicio' || caixa.etapa === 'recibo') &&
        caixa.erro &&
        !caixa.carrinho.atendimento && (
          <div role="alert" className="banner-erro">
            {caixa.erro.mensagem}
          </div>
        )}

      {caixa.etapa === 'inicio' && (
        <main className="tela-inicio">
          <motion.section
            className="card-inicio"
            initial={{ opacity: 0, y: 12 }}
            animate={{ opacity: 1, y: 0 }}
            transition={{ duration: 0.22 }}
          >
            <Vidro />
            <span className="selo-inicio">
              <MaterialIcon name="barcode_scanner" size={18} />
              Autoatendimento rápido
            </span>
            <h1 className="titulo-inicio">Bora passar as compras?</h1>
            <p className="subtitulo-inicio">
              Bipe seus produtos no leitor, ajuste quantidades no cupom e pague em
              dinheiro, cartão ou Pix.
            </p>
            <button
              ref={botaoInicioRef}
              type="button"
              className="btn-primario-grande"
              onClick={caixa.iniciarCompra}
            >
              <MaterialIcon name="shopping_cart" size={24} />
              Começar compras
            </button>
          </motion.section>
        </main>
      )}

      {caixa.etapa === 'passando' && (
        <main className="totem-grade">
          <h1 className="sr-only">Passar compras no totem Bip!</h1>
          <section className="painel-leitor" aria-label="Leitura de produtos">
            <form className="card-leitor" onSubmit={handleSubmitCodigo} noValidate>
              <label htmlFor="campo-codigo-totem" className="label-leitor">
                <MaterialIcon name="barcode_scanner" size={22} />
                <span>Bipa ou digita o código</span>
              </label>

              {/* Microinteração 2: erro faz shake ±6 px no campo (sem remontar o input) */}
              <div ref={linhaCodigoScope} className="campo-codigo-linha">
                <input
                  ref={campoCodigoRef}
                  id="campo-codigo-totem"
                  type="text"
                  autoComplete="off"
                  className={`campo-codigo-input ${caixa.erro ? 'tem-erro' : ''}`}
                  placeholder="Código de barras ou nome do produto"
                  value={caixa.codigo}
                  onChange={(e) => caixa.alterarCodigo(e.target.value)}
                  readOnly={caixa.carregando}
                  aria-invalid={Boolean(caixa.erro)}
                />
                <button
                  type="submit"
                  className="btn-bipar"
                  disabled={caixa.carregando || !caixa.codigo.trim()}
                >
                  <MaterialIcon name="add" size={22} />
                  Bipar
                </button>
              </div>

              <div aria-live="assertive" aria-atomic="true">
                {caixa.erro && (
                  <div className="banner-erro" role="alert">
                    <MaterialIcon name="error" size={22} />
                    <span>{caixa.erro.mensagem}</span>
                  </div>
                )}
              </div>

              {caixa.sugestoes.length > 0 && (
                <ul className="lista-sugestoes" aria-label="Sugestões de produtos">
                  {caixa.sugestoes.map((produto) => (
                    <li key={produto.codigo}>
                      <button
                        type="button"
                        className="item-sugestao-btn"
                        disabled={caixa.carregando}
                        onClick={() => void caixa.biparCodigo(produto.codigo)}
                      >
                        <div>
                          <span className="sugestao-nome">
                            {produto.nome}
                            {produto.quantidade === 0 && (
                              <span className="badge-esgotado">Esgotado</span>
                            )}
                          </span>
                          <span className="sugestao-meta mono-num">
                            {produto.codigo} · Estoque: {produto.quantidade}
                          </span>
                        </div>
                        <span className="sugestao-preco mono-num">
                          {formatarCentavos(produto.preco_centavos)}
                        </span>
                      </button>
                    </li>
                  ))}
                </ul>
              )}

              {caixa.buscandoSugestoes && caixa.sugestoes.length === 0 && (
                <div
                  style={{
                    fontSize: '0.85rem',
                    color: 'var(--cor-tinta-suave)',
                    display: 'flex',
                    alignItems: 'center',
                    gap: 6,
                  }}
                >
                  <MaterialIcon name="search" size={16} />
                  Procurando produtos...
                </div>
              )}
            </form>

            <div className="teclado-card">
              <Vidro />
              <TecladoNumerico
                desabilitado={caixa.carregando}
                onDigito={caixa.digitarTecla}
                onApagar={caixa.apagarTecla}
                onLimpar={caixa.limparCodigo}
              />
            </div>
          </section>

          <CarrinhoRecibo
            carrinho={caixa.carrinho}
            ultimoBip={caixa.ultimoBip}
            carregando={caixa.carregando}
            onAlterarQuantidade={(cod, qtd) => void caixa.alterarQuantidade(cod, qtd)}
            onRemoverItem={(cod) => void caixa.removerItem(cod)}
            onCancelarCompra={() => void caixa.cancelarCompra()}
            onChamarAtendenteIdade={() => void caixa.chamarAtendente('idade')}
            onPagar={caixa.irParaPagamento}
          />
        </main>
      )}

      {caixa.etapa === 'pagamento' && caixa.pagamentoAtivo && (
        <EstadoPagamento
          pagamento={caixa.pagamentoAtivo}
          ocupado={caixa.carregando}
          erro={caixa.erro?.mensagem}
          simular={caixa.simularPagamento}
          repetir={caixa.tentarPagamentoNovamente}
          trocar={caixa.trocarFormaPagamento}
          desistir={caixa.voltarParaCarrinho}
        />
      )}
      {caixa.etapa === 'pagamento' && !caixa.pagamentoAtivo && (
        <PainelPagamento
          totalCentavos={caixa.carrinho.total_centavos}
          carregando={caixa.carregando}
          erro={caixa.erro}
          onVoltar={caixa.voltarParaCarrinho}
          onConfirmar={(forma, recebido) =>
            void caixa.confirmarPagamento(forma, recebido)
          }
        />
      )}

      {caixa.etapa === 'recibo' && caixa.vendaConcluida && (
        <ReciboVenda venda={caixa.vendaConcluida} onNovaCompra={caixa.novaCompra} />
      )}
    </div>
  )
}
