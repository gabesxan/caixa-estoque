import { motion, useReducedMotion } from 'motion/react'

export function IndicadorLiquido({ grupo }: { grupo: 'gerente' | 'pagamento' }) {
  const reduzir = useReducedMotion()
  return (
    <span aria-hidden="true" className="trilho-liquido">
      <motion.span
        layoutId={grupo + '-rastro'}
        className="rastro-liquido"
        transition={{ duration: reduzir ? 0 : 0.34, ease: [0.22, 1, 0.36, 1] }}
      />
      <motion.span
        layoutId={grupo + '-pilula'}
        className="pilula-liquida"
        transition={{ duration: reduzir ? 0 : 0.25, ease: [0.22, 1, 0.36, 1] }}
      />
    </span>
  )
}
