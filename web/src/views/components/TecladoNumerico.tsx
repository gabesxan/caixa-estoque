// Camada VIEW (MVC) — Teclado numérico na tela para o totem.
// Alvos >= 56px e microinteração 2 da direção visual: tecla afunda (scale 0.94).

import { motion } from 'motion/react'
import { MaterialIcon } from './MaterialIcon'

interface TecladoNumericoProps {
  onDigito: (digito: string) => void
  onApagar: () => void
  onLimpar: () => void
  desabilitado?: boolean
  /** Quando true, troca "Limpar" por vírgula decimal (útil na tela de pagamento em dinheiro). */
  permitirVirgula?: boolean
}

const TECLAS_NUMERICAS = ['7', '8', '9', '4', '5', '6', '1', '2', '3'] as const

export function TecladoNumerico({
  onDigito,
  onApagar,
  onLimpar,
  desabilitado = false,
  permitirVirgula = false,
}: TecladoNumericoProps) {
  return (
    <div className="teclado-grade" role="group" aria-label="Teclado numérico do totem">
      {TECLAS_NUMERICAS.map((digito) => (
        <motion.button
          key={digito}
          type="button"
          className="tecla-btn"
          disabled={desabilitado}
          whileTap={{ scale: 0.94 }}
          transition={{ type: 'spring', duration: 0.26, bounce: 0.22 }}
          onClick={() => onDigito(digito)}
        >
          {digito}
        </motion.button>
      ))}

      {permitirVirgula ? (
        <motion.button
          type="button"
          className="tecla-btn"
          disabled={desabilitado}
          whileTap={{ scale: 0.94 }}
          transition={{ type: 'spring', duration: 0.26, bounce: 0.22 }}
          onClick={() => onDigito(',')}
          aria-label="Vírgula decimal"
        >
          ,
        </motion.button>
      ) : (
        <motion.button
          type="button"
          className="tecla-btn acao-texto"
          disabled={desabilitado}
          whileTap={{ scale: 0.94 }}
          transition={{ type: 'spring', duration: 0.26, bounce: 0.22 }}
          onClick={onLimpar}
        >
          Limpar
        </motion.button>
      )}

      <motion.button
        type="button"
        className="tecla-btn"
        disabled={desabilitado}
        whileTap={{ scale: 0.94 }}
        transition={{ type: 'spring', duration: 0.26, bounce: 0.22 }}
        onClick={() => onDigito('0')}
      >
        0
      </motion.button>

      <motion.button
        type="button"
        className="tecla-btn acao-texto"
        disabled={desabilitado}
        whileTap={{ scale: 0.94 }}
        transition={{ type: 'spring', duration: 0.26, bounce: 0.22 }}
        onClick={onApagar}
        aria-label="Apagar último dígito"
      >
        <MaterialIcon name="backspace" size={22} />
        <span>Apagar</span>
      </motion.button>
    </div>
  )
}
