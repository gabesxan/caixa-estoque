import { Vidro } from './Vidro'
import { useEffect, useRef } from 'react'
import type { Pagamento, ResultadoSimulacaoPagamento } from '../../models/contrato'
import { formatarCentavos } from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface Props {
  pagamento: Pagamento
  ocupado: boolean
  erro?: string
  simular: (resultado: ResultadoSimulacaoPagamento) => void
  repetir: () => void
  trocar: () => void
  desistir: () => void
}

export function EstadoPagamento({
  pagamento,
  ocupado,
  erro,
  simular,
  repetir,
  trocar,
  desistir,
}: Props) {
  const titulo = useRef<HTMLHeadingElement>(null)
  const recusado = pagamento.estado === 'recusado'
  const pix = pagamento.forma === 'pix'
  useEffect(() => {
    titulo.current?.focus()
  }, [pagamento.estado, pagamento.forma])
  return (
    <main className="tela-pagamento">
      <section className="card-pagamento estado-pagamento">
        <Vidro />
        <div className="selo-demo-topo">
          <MaterialIcon name="info" size={16} />
          Pagamento de demonstração · sem cobrança real
        </div>
        <div className="estado-total">
          <span>{pix ? 'Pix' : 'Cartão'} · Total da compra</span>
          <strong className="mono-num">
            {formatarCentavos(pagamento.total_centavos)}
          </strong>
        </div>
        <div
          className={recusado ? 'estado-mensagem recusado' : 'estado-mensagem'}
          aria-live="polite"
        >
          <MaterialIcon
            name={recusado ? 'error' : pix ? 'qr_code_scanner' : 'contactless'}
            size={36}
          />
          <h1 tabIndex={-1} ref={titulo}>
            {recusado
              ? 'Pagamento não autorizado'
              : pix
                ? 'Aponte a câmera pro QR Pix'
                : 'Aguardando a maquininha...'}
          </h1>
          <p>
            {recusado
              ? 'Confira o saldo ou tente outra forma'
              : pix
                ? 'Assim que cair, o recibo sai na hora'
                : 'Encoste ou insira o cartão no leitor'}
          </p>
        </div>
        {!recusado && pix && (
          <div className="pix-exemplo">
            <svg viewBox="0 0 32 32" aria-hidden="true" width="96" height="96">
              <rect width="32" height="32" fill="white" />
              <path
                fill="none"
                stroke="currentColor"
                strokeWidth="2"
                d="M3 3h8v8H3z M21 3h8v8h-8z M3 21h8v8H3z M15 3v8m0 3h10v4h4v8h-8v3m-6-12v9h4M3 16h7m9 6h5"
              />
              <path d="M5 5h4v4H5z M23 5h4v4h-4z M5 23h4v4H5z" />
            </svg>
            <div>
              <strong>QR de exemplo</strong>
              <p>Pix copia e cola de exemplo</p>
              <code>{pagamento.pix_copia_cola}</code>
            </div>
          </div>
        )}
        {erro && (
          <p role="alert" className="banner-erro">
            {erro}
          </p>
        )}
        {recusado ? (
          <div className="acoes-demo">
            <button disabled={ocupado} className="btn-primario-grande" onClick={repetir}>
              Tentar de novo
            </button>
            <button disabled={ocupado} className="btn-secundario" onClick={trocar}>
              Trocar forma de pagamento
            </button>
          </div>
        ) : (
          <div className="painel-professor">
            <h2>Painel da demonstração (professor)</h2>
            <div className="acoes-demo">
              <button
                disabled={ocupado}
                className="btn-secundario"
                onClick={() => simular('aprovado')}
              >
                Simular aprovado
              </button>
              <button
                disabled={ocupado}
                className="btn-secundario"
                onClick={() => simular('recusado')}
              >
                Simular recusado
              </button>
            </div>
          </div>
        )}
        <button disabled={ocupado} className="btn-secundario" onClick={desistir}>
          Desistir e voltar ao carrinho
        </button>
      </section>
    </main>
  )
}
