import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Overlay "Atendente a caminho!" (C3).
// Exibido sobre o totem sem perder o carrinho enquanto o atendente vem ajudar ou liberar +18.

import { useEffect, useRef } from 'react'
import type { Atendimento } from '../../models/contrato'
import { rotuloMotivoAtendimento } from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface AtendenteOverlayProps {
  erro?: string
  atendimento: Atendimento
  carregando: boolean
  onConfirmarLiberacao: () => void
}

export function AtendenteOverlay({
  atendimento,
  erro,
  carregando,
  onConfirmarLiberacao,
}: AtendenteOverlayProps) {
  const botaoLiberarRef = useRef<HTMLButtonElement>(null)

  const dialog = useRef<HTMLDialogElement>(null)
  useEffect(() => {
    const modal = dialog.current
    modal?.showModal()
    botaoLiberarRef.current?.focus()
    return () => modal?.close()
  }, [])

  return (
    <dialog
      ref={dialog}
      onCancel={(e) => e.preventDefault()}
      className="atendente-backdrop"
      role="dialog"
      aria-modal="true"
      aria-labelledby="titulo-atendente-overlay"
    >
      <section className="atendente-card">
        <Vidro />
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

        {erro && (
          <p role="alert" className="banner-erro">
            {erro}
          </p>
        )}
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
    </dialog>
  )
}
