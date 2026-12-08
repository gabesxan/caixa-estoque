import { IndicadorLiquido } from './IndicadorLiquido'
import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Tela de pagamento (Dinheiro, Cartão, Pix).
// No dinheiro, calcula o troco ao vivo e oferece atalhos de notas + teclado numérico.

import { useEffect, useRef, useState } from 'react'
import type { FormaPagamento } from '../../models/contrato'
import type { ErroCaixa } from '../../controllers/useCaixa'
import {
  formatarCentavos,
  parseReaisParaCentavos,
  sugerirValoresDinheiro,
} from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'
import { TecladoNumerico } from './TecladoNumerico'

interface PainelPagamentoProps {
  totalCentavos: number
  carregando: boolean
  erro: ErroCaixa | null
  onVoltar: () => void
  onConfirmar: (forma: FormaPagamento, recebidoCentavos?: number) => void
}

export function PainelPagamento({
  totalCentavos,
  carregando,
  erro,
  onVoltar,
  onConfirmar,
}: PainelPagamentoProps) {
  const [forma, setForma] = useState<FormaPagamento>('dinheiro')
  const [valorTexto, setValorTexto] = useState('')
  const tituloPagamentoRef = useRef<HTMLHeadingElement>(null)

  // Move o foco para o cabeçalho do pagamento ao abrir a tela (navegação por teclado).
  useEffect(() => {
    tituloPagamentoRef.current?.focus()
  }, [])

  const recebidoCentavos = parseReaisParaCentavos(valorTexto)
  const faltaCentavos =
    recebidoCentavos === null ? totalCentavos : totalCentavos - recebidoCentavos
  const trocoPrevisto =
    recebidoCentavos !== null && recebidoCentavos >= totalCentavos
      ? recebidoCentavos - totalCentavos
      : null

  const sugestoesDinheiro = sugerirValoresDinheiro(totalCentavos)

  const podeConfirmar =
    !carregando &&
    (forma !== 'dinheiro' ||
      (recebidoCentavos !== null && recebidoCentavos >= totalCentavos))

  function selecionarAtalho(centavos: number) {
    const reais = (centavos / 100).toFixed(2).replace('.', ',')
    setValorTexto(reais)
  }

  function adicionarDigito(digito: string) {
    if (digito === ',' && valorTexto.includes(',')) return
    setValorTexto((atual) => (atual.length < 10 ? `${atual}${digito}` : atual))
  }

  function handleConfirmar() {
    if (forma === 'dinheiro') {
      onConfirmar('dinheiro', recebidoCentavos ?? undefined)
    } else {
      onConfirmar(forma)
    }
  }

  return (
    <main className="tela-pagamento" aria-label="Pagamento da compra">
      <h1 className="sr-only">Pagamento da compra no totem Bip!</h1>
      <section className="card-pagamento">
        <Vidro />
        <div className="selo-demo-topo">
          <MaterialIcon name="info" size={16} />
          Pagamento de demonstração · sem cobrança real
        </div>
        <div className="pagamento-topo">
          <button
            type="button"
            className="btn-secundario"
            disabled={carregando}
            onClick={onVoltar}
          >
            <MaterialIcon name="arrow_back" size={20} />
            Voltar ao carrinho
          </button>

          <div style={{ textAlign: 'right' }}>
            <div className="total-rotulo">Total da compra</div>
            <div className="total-valor mono-num">{formatarCentavos(totalCentavos)}</div>
          </div>
        </div>

        <div>
          <h2
            ref={tituloPagamentoRef}
            tabIndex={-1}
            style={{ margin: '0 0 12px', fontSize: '1.15rem', fontWeight: 800 }}
          >
            Como você prefere pagar?
          </h2>
          <div className="formas-grade" role="radiogroup" aria-label="Forma de pagamento">
            <button
              type="button"
              role="radio"
              aria-checked={forma === 'dinheiro'}
              className={`forma-btn ${forma === 'dinheiro' ? 'selecionada' : ''}`}
              onClick={() => setForma('dinheiro')}
            >
              {forma === 'dinheiro' && <IndicadorLiquido grupo="pagamento" />}
              <MaterialIcon name="payments" size={26} />
              <span>Dinheiro</span>
            </button>

            <button
              type="button"
              role="radio"
              aria-checked={forma === 'cartao'}
              className={`forma-btn ${forma === 'cartao' ? 'selecionada' : ''}`}
              onClick={() => setForma('cartao')}
            >
              {forma === 'cartao' && <IndicadorLiquido grupo="pagamento" />}
              <MaterialIcon name="credit_card" size={26} />
              <span>Cartão</span>
            </button>

            <button
              type="button"
              role="radio"
              aria-checked={forma === 'pix'}
              className={`forma-btn ${forma === 'pix' ? 'selecionada' : ''}`}
              onClick={() => setForma('pix')}
            >
              {forma === 'pix' && <IndicadorLiquido grupo="pagamento" />}
              <MaterialIcon name="qr_code_scanner" size={26} />
              <span>Pix</span>
            </button>
          </div>
        </div>

        <div aria-live="assertive" aria-atomic="true">
          {erro && (
            <div className="banner-erro" role="alert">
              <MaterialIcon name="error" size={22} />
              <span>{erro.mensagem}</span>
            </div>
          )}
        </div>

        {forma === 'dinheiro' ? (
          <div className="bloco-dinheiro">
            <div style={{ display: 'flex', flexDirection: 'column', gap: 14 }}>
              <label htmlFor="campo-valor-recebido" className="label-leitor">
                Valor recebido (R$)
              </label>
              <input
                id="campo-valor-recebido"
                type="text"
                inputMode="decimal"
                className="campo-codigo-input"
                placeholder="Ex.: 20,00"
                value={valorTexto}
                onChange={(e) => setValorTexto(e.target.value)}
                disabled={carregando}
              />

              <div>
                <div
                  style={{
                    fontSize: '0.85rem',
                    fontWeight: 700,
                    color: 'var(--cor-tinta-suave)',
                    marginBottom: 8,
                  }}
                >
                  Atalhos rápidos
                </div>
                <div className="chips-atalho">
                  {sugestoesDinheiro.map((valor, idx) => (
                    <button
                      key={valor}
                      type="button"
                      className="chip-valor"
                      onClick={() => selecionarAtalho(valor)}
                    >
                      {idx === 0
                        ? `Exato (${formatarCentavos(valor)})`
                        : formatarCentavos(valor)}
                    </button>
                  ))}
                </div>
              </div>

              <div
                className={`preview-troco ${trocoPrevisto === null ? 'insuficiente' : ''}`}
                aria-live="polite"
              >
                {trocoPrevisto !== null ? (
                  <>
                    <span style={{ fontWeight: 800 }}>Troco previsto</span>
                    <span
                      className="mono-num"
                      style={{ fontSize: '1.45rem', fontWeight: 800 }}
                    >
                      {formatarCentavos(trocoPrevisto)}
                    </span>
                  </>
                ) : (
                  <>
                    <span style={{ fontWeight: 800 }}>Falta receber</span>
                    <span
                      className="mono-num"
                      style={{ fontSize: '1.25rem', fontWeight: 800 }}
                    >
                      {formatarCentavos(Math.max(0, faltaCentavos))}
                    </span>
                  </>
                )}
              </div>
            </div>

            <TecladoNumerico
              permitirVirgula
              desabilitado={carregando}
              onDigito={adicionarDigito}
              onApagar={() => setValorTexto((atual) => atual.slice(0, -1))}
              onLimpar={() => setValorTexto('')}
            />
          </div>
        ) : (
          <div
            style={{
              padding: '22px',
              borderRadius: 'var(--raio-md)',
              border: '2px dashed var(--cor-borda)',
              background: 'var(--cor-fundo)',
              display: 'flex',
              alignItems: 'center',
              gap: 14,
            }}
          >
            <MaterialIcon
              name={forma === 'cartao' ? 'credit_card' : 'qr_code_scanner'}
              size={34}
            />
            <div>
              <div style={{ fontWeight: 800, fontSize: '1.05rem' }}>
                {forma === 'cartao'
                  ? 'Encoste ou insira o cartão na maquininha'
                  : 'Aponte a câmera para o QR Code Pix'}
              </div>
              <div style={{ color: 'var(--cor-tinta-suave)', fontSize: '0.92rem' }}>
                Valor exato de{' '}
                <strong className="mono-num">{formatarCentavos(totalCentavos)}</strong>,
                sem troco.
              </div>
            </div>
          </div>
        )}

        <button
          type="button"
          className="btn-primario-grande btn-pagar-full"
          disabled={!podeConfirmar}
          onClick={handleConfirmar}
        >
          <MaterialIcon name="check_circle" size={24} />
          {carregando ? 'Finalizando...' : 'Confirmar pagamento'}
        </button>
      </section>
    </main>
  )
}
