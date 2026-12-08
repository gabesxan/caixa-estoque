// Camada CONTROLLER (MVC) — Hook useCaixa.
// Centraliza o estado do totem de autoatendimento (incluindo máquina de estados do
// pagamento simulado e chamado de atendente / conferência +18) e coordena as chamadas
// à camada Service. As Views recebem apenas dados prontos e funções de ação.

import { useCallback, useEffect, useRef, useState } from 'react'
import {
  CARRINHO_VAZIO,
  ErroApi,
  type Carrinho,
  type CodigoErroApi,
  type FormaPagamento,
  type MotivoAtendimento,
  type Pagamento,
  type Produto,
  type ResultadoSimulacaoPagamento,
  type Venda,
} from '../models/contrato'
import {
  mensagemErroCaixa,
  normalizarCodigo,
  validarCodigo,
} from '../models/formatadores'
import {
  adicionarItemCarrinho,
  atualizarQuantidadeItem,
  buscarProdutos,
  cancelarCarrinho,
  cancelarPagamentoApi,
  chamarAtendenteApi,
  finalizarPagamento,
  iniciarPagamentoSimulado,
  liberarAtendenteApi,
  obterCarrinho,
  obterPagamento,
  removerItemCarrinho,
  simularPagamentoApi,
} from '../services/api'

export type EtapaCaixa = 'inicio' | 'passando' | 'pagamento' | 'recibo'

export interface ErroCaixa {
  mensagem: string
  codigo: CodigoErroApi
  /** Contador incremental para reativar a animação de shake em erros repetidos. */
  id: number
}

export interface UltimoBip {
  codigo: string
  /** Contador incremental para reativar o flash verde e o pulso no total. */
  id: number
}

export function useCaixa() {
  const [etapa, setEtapa] = useState<EtapaCaixa>('inicio')
  const [carrinho, setCarrinho] = useState<Carrinho>(CARRINHO_VAZIO)
  const [codigo, setCodigo] = useState('')
  const [sugestoes, setSugestoes] = useState<Produto[]>([])
  const [buscandoSugestoes, setBuscandoSugestoes] = useState(false)
  const [carregando, setCarregando] = useState(false)
  const [erro, setErro] = useState<ErroCaixa | null>(null)
  const [ultimoBip, setUltimoBip] = useState<UltimoBip | null>(null)
  const [pagamentoAtivo, setPagamentoAtivo] = useState<Pagamento | null>(null)
  const [vendaConcluida, setVendaConcluida] = useState<Venda | null>(null)

  const contadorErroRef = useRef(0)
  const contadorBipRef = useRef(0)

  const registrarErro = useCallback((err: unknown) => {
    contadorErroRef.current += 1
    if (err instanceof ErroApi) {
      setErro({
        codigo: err.codigo,
        mensagem: mensagemErroCaixa(err.codigo, err.message),
        id: contadorErroRef.current,
      })
      return
    }
    setErro({
      codigo: 'DESCONHECIDO',
      mensagem: mensagemErroCaixa('DESCONHECIDO'),
      id: contadorErroRef.current,
    })
  }, [])

  /** Limpa o alerta de erro atual na tela (ação local, sem chamada HTTP). */
  const limparErro = useCallback(() => {
    setErro(null)
  }, [])

  // Sincroniza o carrinho e eventual pagamento em andamento ao abrir o totem (GET /api/carrinho e GET /api/pagamento).
  useEffect(() => {
    let ativo = true
    Promise.all([obterCarrinho(), obterPagamento().catch(() => ({ pagamento: null }))])
      .then(([dadosCarrinho, dadosPagamento]) => {
        if (!ativo) return
        setCarrinho(dadosCarrinho)
        if (dadosPagamento.pagamento) {
          setPagamentoAtivo(dadosPagamento.pagamento)
          setEtapa('pagamento')
        } else if (dadosCarrinho.itens.length > 0) {
          setEtapa('passando')
        }
      })
      .catch(() => {
        // Se a API ainda estiver offline no carregamento inicial, mantém tela inicial limpa.
      })
    return () => {
      ativo = false
    }
  }, [])

  // Busca sugestões por nome ou prefixo de código (GET /api/produtos?busca=) com debounce de 180 ms.
  useEffect(() => {
    const termo = codigo.trim()
    if (etapa !== 'passando' || termo.length < 2) {
      setSugestoes([])
      setBuscandoSugestoes(false)
      return
    }

    let cancelado = false
    setBuscandoSugestoes(true)
    const timer = window.setTimeout(() => {
      buscarProdutos(termo)
        .then((res) => {
          if (!cancelado) {
            setSugestoes(res.produtos.slice(0, 5))
          }
        })
        .catch(() => {
          if (!cancelado) {
            setSugestoes([])
          }
        })
        .finally(() => {
          if (!cancelado) {
            setBuscandoSugestoes(false)
          }
        })
    }, 180)

    return () => {
      cancelado = true
      window.clearTimeout(timer)
    }
  }, [codigo, etapa])

  /** Sai da tela de boas-vindas e abre a tela de leitura de produtos (ação local). */
  const iniciarCompra = useCallback(() => {
    setErro(null)
    setEtapa('passando')
  }, [])

  /** Atualiza o texto do campo de código/busca e limpa erro anterior (ação local; dispara busca com debounce). */
  const alterarCodigo = useCallback((valor: string) => {
    setCodigo(valor)
    setErro(null)
  }, [])

  /** Acrescenta um dígito do teclado na tela ao campo de código (ação local). */
  const digitarTecla = useCallback((tecla: string) => {
    setCodigo((atual) => (atual.length < 32 ? `${atual}${tecla}` : atual))
    setErro(null)
  }, [])

  /** Remove o último caractere do campo de código (ação local). */
  const apagarTecla = useCallback(() => {
    setCodigo((atual) => atual.slice(0, -1))
    setErro(null)
  }, [])

  /** Limpa o campo de código e a lista de sugestões (ação local). */
  const limparCodigo = useCallback(() => {
    setCodigo('')
    setSugestoes([])
    setErro(null)
  }, [])

  /** Valida e adiciona 1 unidade do produto ao carrinho via POST /api/carrinho/itens. */
  const biparCodigo = useCallback(
    async (codigoOpcional?: string): Promise<boolean> => {
      const alvo = normalizarCodigo(codigoOpcional ?? codigo)
      if (!validarCodigo(alvo)) {
        contadorErroRef.current += 1
        setErro({
          codigo: 'INVALIDO',
          mensagem: 'Digite ou bipe um código válido',
          id: contadorErroRef.current,
        })
        return false
      }

      setCarregando(true)
      setErro(null)
      try {
        const atualizado = await adicionarItemCarrinho(alvo, 1)
        setCarrinho(atualizado)
        setCodigo('')
        setSugestoes([])
        setEtapa('passando')
        contadorBipRef.current += 1
        setUltimoBip({ codigo: alvo, id: contadorBipRef.current })
        return true
      } catch (err) {
        registrarErro(err)
        return false
      } finally {
        setCarregando(false)
      }
    },
    [codigo, registrarErro],
  )

  /** Altera a quantidade de um item no carrinho (0 remove) via PUT /api/carrinho/itens/:codigo. */
  const alterarQuantidade = useCallback(
    async (codigoItem: string, novaQuantidade: number): Promise<boolean> => {
      setCarregando(true)
      setErro(null)
      try {
        const atualizado = await atualizarQuantidadeItem(
          codigoItem,
          Math.max(0, novaQuantidade),
        )
        setCarrinho(atualizado)
        if (novaQuantidade > 0) {
          contadorBipRef.current += 1
          setUltimoBip({ codigo: codigoItem, id: contadorBipRef.current })
        }
        return true
      } catch (err) {
        registrarErro(err)
        return false
      } finally {
        setCarregando(false)
      }
    },
    [registrarErro],
  )

  /** Remove um item do carrinho via DELETE /api/carrinho/itens/:codigo. */
  const removerItem = useCallback(
    async (codigoItem: string): Promise<boolean> => {
      setCarregando(true)
      setErro(null)
      try {
        const atualizado = await removerItemCarrinho(codigoItem)
        setCarrinho(atualizado)
        return true
      } catch (err) {
        registrarErro(err)
        return false
      } finally {
        setCarregando(false)
      }
    },
    [registrarErro],
  )

  /** Cancela a compra esvaziando o carrinho via DELETE /api/carrinho e volta ao início. */
  const cancelarCompra = useCallback(async (): Promise<boolean> => {
    setCarregando(true)
    setErro(null)
    try {
      const vazio = await cancelarCarrinho()
      setCarrinho(vazio)
      setCodigo('')
      setSugestoes([])
      setPagamentoAtivo(null)
      setVendaConcluida(null)
      setEtapa('inicio')
      return true
    } catch (err) {
      registrarErro(err)
      return false
    } finally {
      setCarregando(false)
    }
  }, [registrarErro])

  /** Avança do carrinho para a tela de pagamento se houver itens e nenhuma pendência +18 (ação local). */
  const irParaPagamento = useCallback(() => {
    if (carrinho.itens.length === 0) {
      contadorErroRef.current += 1
      setErro({
        codigo: 'CARRINHO_VAZIO',
        mensagem: mensagemErroCaixa('CARRINHO_VAZIO'),
        id: contadorErroRef.current,
      })
      return
    }
    if (carrinho.pendente_atendente) {
      contadorErroRef.current += 1
      setErro({
        codigo: 'AGUARDANDO_ATENDENTE',
        mensagem: mensagemErroCaixa('AGUARDANDO_ATENDENTE'),
        id: contadorErroRef.current,
      })
      return
    }
    setErro(null)
    setEtapa('pagamento')
  }, [carrinho.itens.length, carrinho.pendente_atendente])

  /** Volta da tela de pagamento para o carrinho; se houver pagamento ativo, cancela via DELETE /api/pagamento. */
  const voltarParaCarrinho = useCallback(async () => {
    setErro(null)
    if (pagamentoAtivo) {
      setCarregando(true)
      try {
        await cancelarPagamentoApi()
        setPagamentoAtivo(null)
      } catch (err) {
        registrarErro(err)
        return
      } finally {
        setCarregando(false)
      }
    }
    setEtapa('passando')
  }, [pagamentoAtivo, registrarErro])

  /** Inicia pagamento: dinheiro finaliza direto (201 Venda); cartão/Pix entram em pendente (202 Pagamento) via POST /api/carrinho/pagamento. */
  const confirmarPagamento = useCallback(
    async (forma: FormaPagamento, recebidoCentavos?: number): Promise<boolean> => {
      if (carrinho.pendente_atendente) {
        contadorErroRef.current += 1
        setErro({
          codigo: 'AGUARDANDO_ATENDENTE',
          mensagem: mensagemErroCaixa('AGUARDANDO_ATENDENTE'),
          id: contadorErroRef.current,
        })
        return false
      }

      if (forma === 'dinheiro') {
        if (
          recebidoCentavos === undefined ||
          recebidoCentavos < carrinho.total_centavos
        ) {
          contadorErroRef.current += 1
          setErro({
            codigo: 'PAGAMENTO_INSUFICIENTE',
            mensagem: mensagemErroCaixa('PAGAMENTO_INSUFICIENTE'),
            id: contadorErroRef.current,
          })
          return false
        }
      }

      setCarregando(true)
      setErro(null)
      try {
        if (forma === 'dinheiro') {
          const venda = await finalizarPagamento('dinheiro', recebidoCentavos)
          setVendaConcluida(venda)
          setPagamentoAtivo(null)
          setCarrinho(CARRINHO_VAZIO)
          setCodigo('')
          setSugestoes([])
          setEtapa('recibo')
          return true
        }

        const res = await iniciarPagamentoSimulado(forma)
        setPagamentoAtivo(res.pagamento)
        setEtapa('pagamento')
        return true
      } catch (err) {
        registrarErro(err)
        return false
      } finally {
        setCarregando(false)
      }
    },
    [carrinho.pendente_atendente, carrinho.total_centavos, registrarErro],
  )

  /** Simula o retorno da maquininha/Pix (aprovado -> 201 Venda; recusado -> 200 Pagamento recusado) via POST /api/pagamento/simular. */
  const simularPagamento = useCallback(
    async (resultado: ResultadoSimulacaoPagamento): Promise<boolean> => {
      setCarregando(true)
      setErro(null)
      try {
        const resposta = await simularPagamentoApi(resultado)
        if ('id' in resposta) {
          setVendaConcluida(resposta)
          setPagamentoAtivo(null)
          setCarrinho(CARRINHO_VAZIO)
          setCodigo('')
          setSugestoes([])
          setEtapa('recibo')
          return true
        }
        setPagamentoAtivo(resposta.pagamento)
        return true
      } catch (err) {
        registrarErro(err)
        try {
          const estadoAtual = await obterPagamento()
          setPagamentoAtivo(estadoAtual.pagamento)
        } catch {
          // Mantém o estado anterior se não conseguir reconsultar.
        }
        return false
      } finally {
        setCarregando(false)
      }
    },
    [registrarErro],
  )

  /** Reenvia a mesma forma (cartão/Pix) após recusa via POST /api/carrinho/pagamento. */
  const tentarPagamentoNovamente = useCallback(async (): Promise<boolean> => {
    if (!pagamentoAtivo) return false
    return confirmarPagamento(pagamentoAtivo.forma)
  }, [confirmarPagamento, pagamentoAtivo])

  /** Cancela o pagamento pendente/recusado via DELETE /api/pagamento e volta para a escolha de forma. */
  const trocarFormaPagamento = useCallback(async (): Promise<boolean> => {
    setCarregando(true)
    setErro(null)
    try {
      await cancelarPagamentoApi()
      setPagamentoAtivo(null)
      return true
    } catch (err) {
      registrarErro(err)
      return false
    } finally {
      setCarregando(false)
    }
  }, [registrarErro])

  /** Abre chamado de atendente (ajuda ou conferência +18) via POST /api/atendente/chamar. */
  const chamarAtendente = useCallback(
    async (motivo: MotivoAtendimento): Promise<boolean> => {
      setCarregando(true)
      setErro(null)
      try {
        const atualizado = await chamarAtendenteApi(motivo)
        setCarrinho(atualizado)
        return true
      } catch (err) {
        registrarErro(err)
        return false
      } finally {
        setCarregando(false)
      }
    },
    [registrarErro],
  )

  /** Confirma liberação simulada do atendente (libera itens +18 e fecha o chamado) via POST /api/atendente/liberar. */
  const liberarAtendente = useCallback(async (): Promise<boolean> => {
    setCarregando(true)
    setErro(null)
    try {
      const atualizado = await liberarAtendenteApi()
      setCarrinho(atualizado)
      return true
    } catch (err) {
      registrarErro(err)
      return false
    } finally {
      setCarregando(false)
    }
  }, [registrarErro])

  /** Limpa o recibo atual e retorna para a tela inicial do totem (ação local). */
  const novaCompra = useCallback(() => {
    setVendaConcluida(null)
    setPagamentoAtivo(null)
    setCodigo('')
    setSugestoes([])
    setErro(null)
    setUltimoBip(null)
    setEtapa('inicio')
  }, [])

  return {
    etapa,
    carrinho,
    codigo,
    sugestoes,
    buscandoSugestoes,
    carregando,
    erro,
    ultimoBip,
    pagamentoAtivo,
    vendaConcluida,
    iniciarCompra,
    alterarCodigo,
    digitarTecla,
    apagarTecla,
    limparCodigo,
    limparErro,
    biparCodigo,
    alterarQuantidade,
    removerItem,
    cancelarCompra,
    irParaPagamento,
    voltarParaCarrinho,
    confirmarPagamento,
    simularPagamento,
    tentarPagamentoNovamente,
    trocarFormaPagamento,
    chamarAtendente,
    liberarAtendente,
    novaCompra,
  }
}
