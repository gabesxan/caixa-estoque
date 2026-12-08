// FilaPainel.tsx — VIEW da fila de clientes, em vidro, no topo do totem.
// Mostra quem está no caixa e quem espera; entrar e chamar falam com a API em C.
import { useState, type FormEvent } from 'react'
import { AnimatePresence, motion } from 'motion/react'
import type { useFila } from '../../controllers/useFila'
import { MaterialIcon } from './MaterialIcon'
import { Vidro } from './Vidro'

/** compacto: só mostra quem está no caixa e quantos esperam (telas de bipar/pagar). */
export function FilaPainel({
  fila,
  compacto = false,
}: {
  fila: ReturnType<typeof useFila>
  compacto?: boolean
}) {
  const [nome, setNome] = useState('')

  function enviar(evento: FormEvent) {
    evento.preventDefault()
    if (nome.trim() === '') return
    void fila.entrar(nome.trim())
    setNome('')
  }

  return (
    <section className="fila-painel" aria-label="Fila do caixa">
      <Vidro />
      <div className="fila-agora" aria-live="polite">
        <MaterialIcon name="store" size={20} />
        {fila.atendendo ? (
          <span>
            Atendendo: <strong>{fila.atendendo.nome}</strong>{' '}
            <span className="fila-senha">#{fila.atendendo.senha}</span>
          </span>
        ) : (
          <span>Caixa livre — pode chegar!</span>
        )}
        {compacto && <span className="fila-contagem">· {fila.tamanho} na fila</span>}
      </div>
      {!compacto && (
        <>
          <ol className="fila-lista" aria-label={`${fila.tamanho} na fila`}>
            <AnimatePresence initial={false}>
              {fila.fila.slice(0, 3).map((cliente) => (
                <motion.li
                  key={cliente.senha}
                  layout
                  initial={{ opacity: 0, x: 16 }}
                  animate={{ opacity: 1, x: 0 }}
                  exit={{ opacity: 0, x: -16 }}
                  transition={{ duration: 0.2 }}
                >
                  {cliente.nome} <span className="fila-senha">#{cliente.senha}</span>
                </motion.li>
              ))}
            </AnimatePresence>
            {fila.tamanho > 3 && (
              <li className="fila-vazia">+{fila.tamanho - 3} na fila</li>
            )}
            {fila.tamanho === 0 && (
              <li className="fila-vazia">Fila vazia por enquanto</li>
            )}
          </ol>

          <form className="fila-acoes" onSubmit={enviar}>
            <label className="sr-only" htmlFor="fila-nome">
              Nome do cliente
            </label>
            <input
              id="fila-nome"
              value={nome}
              maxLength={39}
              placeholder="Seu nome"
              onChange={(e) => setNome(e.target.value)}
            />
            <button type="submit" className="btn-secundario">
              <MaterialIcon name="add" size={18} />
              Entrar na fila
            </button>
            <button
              type="button"
              className="btn-secundario"
              onClick={() => void fila.chamarProximo()}
            >
              <MaterialIcon name="notifications_active" size={18} />
              Chamar próximo
            </button>
          </form>
        </>
      )}
      {fila.erro && (
        <p role="alert" className="fila-erro">
          {fila.erro}
        </p>
      )}
    </section>
  )
}
