// useFila.ts — CONTROLLER (MVC) da fila de clientes do totem.
// Lê a fila da API em C a cada 2 s (assim o painel acompanha a venda que
// libera o caixa) e expõe as ações entrar e chamar próximo.
import { useCallback, useEffect, useState } from 'react'
import { chamarProximoDaFila, entrarNaFila, obterFila } from '../services/api'
import type { RespostaFila } from '../models/contrato'
import { ErroApi } from '../models/contrato'

const FILA_VAZIA: RespostaFila = { atendendo: null, fila: [], tamanho: 0 }

export function useFila() {
  const [estado, setEstado] = useState<RespostaFila>(FILA_VAZIA)
  const [erro, setErro] = useState<string | null>(null)

  const atualizar = useCallback(async () => {
    try {
      setEstado(await obterFila())
    } catch {
      /* sem conexão: mantém o último estado */
    }
  }, [])

  useEffect(() => {
    void atualizar()
    const id = window.setInterval(() => void atualizar(), 2000)
    return () => window.clearInterval(id)
  }, [atualizar])

  const executar = useCallback(async (acao: () => Promise<RespostaFila>) => {
    try {
      setEstado(await acao())
      setErro(null)
    } catch (e) {
      setErro(e instanceof ErroApi ? e.message : 'Não foi possível falar com o caixa')
    }
  }, [])

  return {
    ...estado,
    erro,
    entrar: (nome: string) => executar(() => entrarNaFila(nome)),
    chamarProximo: () => executar(chamarProximoDaFila),
  }
}
