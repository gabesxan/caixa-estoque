import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Cupom do carrinho com estética de papel térmico.
// Microinteração 1: flash verde 180 ms no item novo + slide curto + pulso leve no total.
// Suporta selos +18 (Conferência / Liberado +18) e faixa que troca a ação principal para chamar atendente.

import { AnimatePresence, motion } from 'motion/react'
import type { Carrinho } from '../../models/contrato'
import type { UltimoBip } from '../../controllers/useCaixa'
import { formatarCentavos } from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface CarrinhoReciboProps {
  carrinho: Carrinho
  ultimoBip: UltimoBip | null
  carregando: boolean
  onAlterarQuantidade: (codigo: string, novaQuantidade: number) => void
  onRemoverItem: (codigo: string) => void
  onCancelarCompra: () => void
  onPagar: () => void
  onChamarAtendenteIdade: () => void
}

export function CarrinhoRecibo({
  carrinho,
  ultimoBip,
  carregando,
  onAlterarQuantidade,
  onRemoverItem,
  onCancelarCompra,
  onPagar,
  onChamarAtendenteIdade,
}: CarrinhoReciboProps) {
  const temItens = carrinho.itens.length > 0
  const pendenteIdade = Boolean(carrinho.pendente_atendente)

  return (
    <section className="cupom-shell" aria-label="Carrinho de compras">
      <Vidro />
      <div className="cupom-cabecalho">
        <div>
          <h2 className="cupom-titulo">Cupom do caixa</h2>
          <span className="cupom-contagem mono-num">
            {carrinho.total_unidades}{' '}
            {carrinho.total_unidades === 1 ? 'unidade' : 'unidades'}
          </span>
        </div>

        {temItens && (
          <button
            type="button"
            className="btn-perigo-discreto"
            disabled={carregando}
            onClick={onCancelarCompra}
          >
            <MaterialIcon name="close" size={18} />
            Cancelar compra
          </button>
        )}
      </div>

      <div className="cupom-lista" role="region" aria-label="Itens passados">
        {!temItens ? (
          <div className="cupom-vazio">
            <MaterialIcon name="shopping_cart" size={44} />
            <p style={{ margin: 0, fontWeight: 700, fontSize: '1.05rem' }}>
              Nenhum produto no cupom ainda
            </p>
            <p style={{ margin: 0, fontSize: '0.9rem' }}>
              Bipe um código de barras ou digite o nome para começar.
            </p>
          </div>
        ) : (
          <AnimatePresence initial={false}>
            {carrinho.itens.map((item) => {
              const acabouDeBipar = ultimoBip?.codigo === item.codigo
              return (
                <motion.article
                  key={item.codigo}
                  layout
                  initial={{ opacity: 0, y: 16, scale: 0.96 }}
                  animate={{ opacity: 1, y: 0, scale: 1 }}
                  exit={{ opacity: 0, x: 14 }}
                  transition={{ type: 'spring', duration: 0.32, bounce: 0.18 }}
                  className="item-cupom"
                >
                  {acabouDeBipar && ultimoBip && (
                    <motion.span
                      key={ultimoBip.id}
                      aria-hidden="true"
                      className="item-cupom-flash"
                      initial={{ opacity: 0.85 }}
                      animate={{ opacity: 0 }}
                      transition={{ duration: 0.18 }}
                    />
                  )}
                  <div>
                    <h3 className="item-cupom-nome">
                      <span>{item.nome}</span>
                      {item.restrito_idade && !item.liberado && (
                        <span className="selo-idade-pendente">
                          <MaterialIcon name="warning" size={14} />
                          <span>+18 · Conferência</span>
                        </span>
                      )}
                      {item.restrito_idade && item.liberado && (
                        <span className="selo-idade-liberado">
                          <MaterialIcon name="check_circle" size={14} />
                          <span>Liberado +18</span>
                        </span>
                      )}
                    </h3>
                    <div className="item-cupom-detalhe mono-num">
                      {item.codigo} · {formatarCentavos(item.preco_centavos)} un.
                    </div>
                  </div>

                  <div className="item-cupom-controles">
                    <button
                      type="button"
                      className="btn-qtd"
                      disabled={carregando}
                      aria-label={`Diminuir quantidade de ${item.nome}`}
                      onClick={() =>
                        onAlterarQuantidade(item.codigo, item.quantidade - 1)
                      }
                    >
                      <MaterialIcon name="remove" size={20} />
                    </button>

                    <span
                      key={item.quantidade}
                      className="qtd-valor mono-num"
                      aria-label={`Quantidade de ${item.nome}`}
                    >
                      {item.quantidade}
                    </span>

                    <button
                      type="button"
                      className="btn-qtd"
                      disabled={carregando || item.quantidade >= item.disponivel}
                      aria-label={`Aumentar quantidade de ${item.nome}`}
                      onClick={() =>
                        onAlterarQuantidade(item.codigo, item.quantidade + 1)
                      }
                    >
                      <MaterialIcon name="add" size={20} />
                    </button>

                    <span className="item-cupom-subtotal mono-num">
                      {formatarCentavos(item.subtotal_centavos)}
                    </span>

                    <button
                      type="button"
                      className="btn-remover"
                      disabled={carregando}
                      aria-label={`Remover ${item.nome} do carrinho`}
                      onClick={() => onRemoverItem(item.codigo)}
                    >
                      <MaterialIcon name="delete" size={20} />
                    </button>
                  </div>
                </motion.article>
              )
            })}
          </AnimatePresence>
        )}
      </div>

      <div className="cupom-rodape">
        <Vidro />
        <div className="total-linha" aria-live="polite" aria-atomic="true">
          <span className="total-rotulo">Total a pagar</span>
          <motion.span
            key={ultimoBip?.id ?? 0}
            className="total-valor mono-num"
            initial={{ scale: 1 }}
            animate={ultimoBip ? { scale: [1, 1.06, 1] } : { scale: 1 }}
            transition={{ duration: 0.2 }}
            data-testid="total-carrinho"
          >
            {formatarCentavos(carrinho.total_centavos)}
          </motion.span>
        </div>

        {pendenteIdade && (
          <div className="faixa-idade-pendente" role="status" aria-live="polite">
            <MaterialIcon name="warning" size={20} />
            <span>
              Tem item +18 no cupom — chame o atendente para liberar o pagamento
            </span>
          </div>
        )}

        {pendenteIdade ? (
          <button
            type="button"
            className="btn-primario-grande btn-pagar-full"
            disabled={!temItens || carregando}
            onClick={onChamarAtendenteIdade}
          >
            <MaterialIcon name="notifications_active" size={24} />
            Chamar atendente (+18)
          </button>
        ) : (
          <button
            type="button"
            className="btn-primario-grande btn-pagar-full"
            disabled={!temItens || carregando}
            onClick={onPagar}
          >
            <MaterialIcon name="payments" size={24} />
            Pagar
          </button>
        )}
      </div>
    </section>
  )
}
