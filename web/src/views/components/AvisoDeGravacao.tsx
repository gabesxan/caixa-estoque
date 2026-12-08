import { useEffect, useState } from 'react'
import { EVENTO_GRAVACAO } from '../../services/api'
import { MaterialIcon } from './MaterialIcon'

export function AvisoDeGravacao() {
  const [pendente, setPendente] = useState(false)
  useEffect(() => {
    function atualizar(evento: Event) {
      setPendente(Boolean((evento as CustomEvent<string | null>).detail))
    }
    window.addEventListener(EVENTO_GRAVACAO, atualizar)
    return () => window.removeEventListener(EVENTO_GRAVACAO, atualizar)
  }, [])
  if (!pendente) return null
  return (
    <aside className="aviso-gravacao">
      <MaterialIcon name="warning" size={18} />
      <span role="status">
        Alteração feita na memória, mas não deu pra salvar no disco agora
      </span>
      <button
        type="button"
        aria-label="Dispensar aviso de gravação"
        onClick={() => setPendente(false)}
      >
        <MaterialIcon name="close" size={18} />
      </button>
    </aside>
  )
}
