// Camada VIEW (MVC) — Overlay "Atendente a caminho!" (C3).
// Exibido sobre o totem sem perder o carrinho enquanto o atendente vem ajudar ou liberar +18.

import { useEffect, useRef } from 'react'
import type { Atendimento } from '../../models/contrato'
import { rotuloMotivoAtendimento } from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface AtendenteOverlayProps {
  atendimento: Atendimento
  carregando: boolean
  onConfirmarLiberacao: () => void
}

export function AtendenteOverlay({
  atendimento,
  carregando,
  onConfirmarLiberacao,
}: AtendenteOverlayProps) {
  const botaoLiberarRef = useRef<HTMLButtonElement>(null)

  useEffect(() => {
    botaoLiberarRef.current?.focus()
  }, [atendimento.motivo])

  return (
    <div
      className="atendente-backdrop"
      role="dialog"
      aria-modal="true"
      aria-labelledby="titulo-atendente-overlay"
    >
      <section className="atendente-card">
        <span className="selo-motivo-atendente">
          <MaterialIcon name="notifications_active" size={18} />
          <span>{rotuloMotivoAtendimento(atendimento.motivo)}</span>
        </span>

        <h2 id="titulo-atendente-overlay" className="titulo-atendente">
          Atendente a caminho!
        </h2>

        <p className="subtitulo-atendente">
          Pode aguardar aqui no caixa que já vem alguém. Seu cupom continua salvo aqui na
          tela.
        </p>

        <div className="painel-demo-atendente">
          <span className="painel-demo-rotulo">
            <MaterialIcon name="info" size={16} />
            Simulação de atendimento (sem login)
          </span>
          <button
            ref={botaoLiberarRef}
            type="button"
            className="btn-primario-grande btn-pagar-full"
            disabled={carregando}
            onClick={onConfirmarLiberacao}
          >
            <MaterialIcon name="verified_user" size={22} />
            {carregando ? 'Liberando...' : 'Confirmar liberação (atendente)'}
          </button>
        </div>
      </section>
    </div>
  )
}
