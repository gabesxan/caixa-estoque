// IndicadorLiquido.tsx — VIEW: a "pílula" que escorre até a aba escolhida.
//
// O truque é o layoutId do Motion: só a aba ativa renderiza este componente.
// Quando outra aba fica ativa, o Motion percebe que o elemento com o mesmo
// layoutId "mudou de lugar" e anima a posição e o tamanho entre as duas abas.
// O rastro anda um pouco mais devagar que a pílula e, com o filtro "fusao-bip"
// (ver Vidro.tsx), os dois se fundem como uma gota.
// Com "reduzir movimento" ligado no sistema, a duração vira 0 (troca na hora).
import { motion, useReducedMotion } from 'motion/react'

// "grupo" separa os indicadores: as abas do gerente e as formas de pagamento
// não podem compartilhar o mesmo layoutId.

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
