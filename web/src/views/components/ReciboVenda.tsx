import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Recibo pós-pagamento com selo de demonstração e toque arcade no troco.
// Microinteração 3: cédulas/moedas de troco_detalhado entram em cascata (stagger 40 ms).

import { useEffect, useRef } from 'react'
import { motion } from 'motion/react'
import type { Venda } from '../../models/contrato'
import {
  descreverDenominacao,
  formatarCentavos,
  formatarDataUnix,
  rotuloFormaPagamento,
} from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface ReciboVendaProps {
  venda: Venda
  onNovaCompra: () => void
}

export function ReciboVenda({ venda, onNovaCompra }: ReciboVendaProps) {
  const temTroco = venda.troco_centavos > 0
  const tituloReciboRef = useRef<HTMLHeadingElement>(null)

  // Após finalizar o pagamento, move o foco para o recibo para leitura e navegação por teclado.
  useEffect(() => {
    tituloReciboRef.current?.focus()
  }, [venda.id])

  return (
    <main className="tela-recibo" aria-label="Recibo da compra">
      <h1 className="sr-only">Recibo da compra no totem Bip!</h1>
      <section className="recibo-papel">
        <Vidro />
        <div className="recibo-borda-topo" aria-hidden="true" />

        <div className="recibo-corpo">
          <div className="selo-demo-topo">
            <MaterialIcon name="info" size={16} />
            <span>Pagamento de demonstração · sem cobrança real</span>
          </div>

          <div className="carimbo-pago">
            <MaterialIcon name="check_circle" size={22} />
            <span>Compra paga</span>
          </div>

          <div style={{ textAlign: 'center' }}>
            <h2
              ref={tituloReciboRef}
              tabIndex={-1}
              style={{ margin: '0 0 4px', fontSize: '1.35rem', fontWeight: 800 }}
            >
              Recibo Bip! #{String(venda.id).padStart(4, '0')}
            </h2>
            <div
              className="mono-num"
              style={{ color: 'var(--cor-tinta-suave)', fontSize: '0.9rem' }}
            >
              {formatarDataUnix(venda.data)} · {rotuloFormaPagamento(venda.forma)}
            </div>
          </div>

          <div className="recibo-itens" aria-label="Itens comprados">
            {venda.itens.map((item) => (
              <div key={item.codigo} className="recibo-linha">
                <span>
                  <strong className="mono-num">{item.quantidade}×</strong> {item.nome}
                </span>
                <span className="mono-num" style={{ fontWeight: 700 }}>
                  {formatarCentavos(item.preco_centavos * item.quantidade)}
                </span>
              </div>
            ))}
          </div>

          <div style={{ display: 'flex', flexDirection: 'column', gap: 6 }}>
            <div className="recibo-linha" style={{ fontSize: '1.2rem', fontWeight: 800 }}>
              <span>Total</span>
              <span className="mono-num">{formatarCentavos(venda.total_centavos)}</span>
            </div>

            {venda.forma === 'dinheiro' && (
              <>
                <div className="recibo-linha" style={{ color: 'var(--cor-tinta-suave)' }}>
                  <span>Recebido</span>
                  <span className="mono-num">
                    {formatarCentavos(venda.recebido_centavos)}
                  </span>
                </div>
                <div className="recibo-linha" style={{ fontWeight: 800 }}>
                  <span>Troco</span>
                  <span className="mono-num">
                    {formatarCentavos(venda.troco_centavos)}
                  </span>
                </div>
              </>
            )}
          </div>

          {temTroco && (
            <div className="bloco-troco-arcade" aria-label="Detalhamento do troco">
              <div
                style={{
                  display: 'flex',
                  justifyContent: 'space-between',
                  alignItems: 'baseline',
                  gap: 12,
                }}
              >
                <h3 className="troco-arcade-titulo">Troco certinho na mão</h3>
                <span
                  className="mono-num"
                  style={{ fontSize: '1.35rem', fontWeight: 800, color: '#ffffff' }}
                >
                  {formatarCentavos(venda.troco_centavos)}
                </span>
              </div>

              <div className="troco-pilhas">
                {venda.troco_detalhado.map((peca, indice) => {
                  const info = descreverDenominacao(peca.valor_centavos)
                  return (
                    <motion.div
                      key={peca.valor_centavos}
                      className={`troco-ficha ${info.tipo}`}
                      initial={{ opacity: 0, y: 12, scale: 0.94 }}
                      animate={{ opacity: 1, y: 0, scale: 1 }}
                      transition={{ delay: indice * 0.04, duration: 0.2 }}
                    >
                      <span className="mono-num">{peca.quantidade}×</span>
                      <span>{info.rotulo}</span>
                    </motion.div>
                  )
                })}
              </div>
            </div>
          )}

          <button
            type="button"
            className="btn-primario-grande btn-pagar-full"
            onClick={onNovaCompra}
          >
            <MaterialIcon name="refresh" size={22} />
            Nova compra
          </button>
        </div>

        <div className="recibo-borda-base" aria-hidden="true" />
      </section>
    </main>
  )
}
