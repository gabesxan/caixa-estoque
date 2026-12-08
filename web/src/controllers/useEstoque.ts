// Camada CONTROLLER (MVC) — Hook useEstoque.
// Centraliza o estado da área do Gerente (resumo, produtos, movimentações e vendas)
// e coordena todas as chamadas às rotas de estoque em src/services/api.ts.

import { useCallback, useEffect, useState } from 'react'
import {
  ErroApi,
  RESUMO_VAZIO,
  type DadosCadastroProduto,
  type DadosEdicaoProduto,
  type DadosInventario,
  type MotivoSaida,
  type Movimento,
  type Produto,
  type ResultadoInventario,
  type ResumoEstoque,
  type Venda,
} from '../models/contrato'
import { mensagemErroEstoque } from '../models/estoque'
import {
  atualizarProduto,
  criarProduto,
  listarMovimentacoes,
  listarProdutos,
  listarVendas,
  obterResumo,
  registrarEntradaEstoque,
  registrarInventario,
  registrarSaidaEstoque,
  removerProduto,
} from '../services/api'

export interface ResultadoAcaoEstoque {
  ok: boolean
  erro?: string
}

export interface ResultadoAcaoInventario extends ResultadoAcaoEstoque {
  inventario?: ResultadoInventario
}

export function useEstoque() {
  const [resumo, setResumo] = useState<ResumoEstoque>(RESUMO_VAZIO)
  const [produtos, setProdutos] = useState<Produto[]>([])
  const [todosProdutosGrafico, setTodosProdutosGrafico] = useState<Produto[]>([])
  const [movimentacoes, setMovimentacoes] = useState<Movimento[]>([])
  const [vendas, setVendas] = useState<Venda[]>([])

  const [busca, setBusca] = useState('')
  const [soEstoqueBaixo, setSoEstoqueBaixo] = useState(false)
  const [carregando, setCarregando] = useState(true)
  const [salvando, setSalvando] = useState(false)
  const [erro, setErro] = useState<string | null>(null)
  const [avisoSucesso, setAvisoSucesso] = useState<string | null>(null)

  const traduzirErro = useCallback((err: unknown): string => {
    if (err instanceof ErroApi) {
      return mensagemErroEstoque(err.codigo, err.message)
    }
    return mensagemErroEstoque('DESCONHECIDO')
  }, [])

  /** Recarrega resumo, lista completa para o gráfico, produtos filtrados, movimentações e vendas via GET /api/resumo, /api/produtos, /api/movimentacoes e /api/vendas. */
  const recarregarTudo = useCallback(
    async (filtroBusca = busca, filtroBaixo = soEstoqueBaixo): Promise<void> => {
      setCarregando(true)
      setErro(null)
      try {
        const [resumoRes, produtosFiltradosRes, produtosTodosRes, movRes, vendasRes] =
          await Promise.all([
            obterResumo(),
            listarProdutos({ busca: filtroBusca, baixo: filtroBaixo }),
            listarProdutos(),
            listarMovimentacoes(),
            listarVendas(),
          ])
        setResumo(resumoRes)
        setProdutos(produtosFiltradosRes.produtos)
        setTodosProdutosGrafico(produtosTodosRes.produtos)
        setMovimentacoes(movRes.movimentacoes)
        setVendas(vendasRes.vendas)
      } catch (err) {
        setErro(traduzirErro(err))
      } finally {
        setCarregando(false)
      }
    },
    [busca, soEstoqueBaixo, traduzirErro],
  )

  // Carga inicial dos painéis do gerente.
  useEffect(() => {
    void recarregarTudo('', false)
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [])

  // Atualiza a tabela de produtos sempre que busca ou filtro de estoque baixo mudarem (GET /api/produtos?busca=&baixo=1).
  useEffect(() => {
    let cancelado = false
    const timer = window.setTimeout(() => {
      listarProdutos({ busca, baixo: soEstoqueBaixo })
        .then((res) => {
          if (!cancelado) {
            setProdutos(res.produtos)
          }
        })
        .catch((err) => {
          if (!cancelado) {
            setErro(traduzirErro(err))
          }
        })
    }, 150)

    return () => {
      cancelado = true
      window.clearTimeout(timer)
    }
  }, [busca, soEstoqueBaixo, traduzirErro])

  /** Atualiza o termo de busca da tabela de produtos (aciona GET /api/produtos?busca=). */
  const alterarBusca = useCallback((valor: string) => {
    setBusca(valor)
    setErro(null)
  }, [])

  /** Alterna o filtro "só estoque baixo" (aciona GET /api/produtos?baixo=1). */
  const alternarEstoqueBaixo = useCallback((ativo?: boolean) => {
    setSoEstoqueBaixo((atual) => (ativo === undefined ? !atual : ativo))
    setErro(null)
  }, [])

  /** Limpa banners de erro e sucesso exibidos na tela (ação local). */
  const limparMensagens = useCallback(() => {
    setErro(null)
    setAvisoSucesso(null)
  }, [])

  /** Cadastra um novo produto via POST /api/produtos e atualiza os painéis. */
  const cadastrarProduto = useCallback(
    async (dados: DadosCadastroProduto): Promise<ResultadoAcaoEstoque> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        const criado = await criarProduto(dados)
        await recarregarTudo(busca, soEstoqueBaixo)
        setAvisoSucesso(`Produto "${criado.nome}" cadastrado com sucesso.`)
        return { ok: true }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  /** Atualiza nome, preço e estoque mínimo de um produto via PUT /api/produtos/:codigo. */
  const editarProduto = useCallback(
    async (codigo: string, dados: DadosEdicaoProduto): Promise<ResultadoAcaoEstoque> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        const atualizado = await atualizarProduto(codigo, dados)
        await recarregarTudo(busca, soEstoqueBaixo)
        setAvisoSucesso(`Produto "${atualizado.nome}" atualizado.`)
        return { ok: true }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  /** Remove um produto via DELETE /api/produtos/:codigo (trata 409 EM_USO se estiver no carrinho). */
  const excluirProduto = useCallback(
    async (codigo: string): Promise<ResultadoAcaoEstoque> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        await removerProduto(codigo)
        await recarregarTudo(busca, soEstoqueBaixo)
        setAvisoSucesso('Produto removido do estoque.')
        return { ok: true }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  /** Registra entrada de unidades no estoque via POST /api/produtos/:codigo/entrada. */
  const darEntrada = useCallback(
    async (
      codigo: string,
      quantidade: number,
      custoCentavos?: number,
    ): Promise<ResultadoAcaoEstoque> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        const atualizado = await registrarEntradaEstoque(
          codigo,
          quantidade,
          custoCentavos,
        )
        await recarregarTudo(busca, soEstoqueBaixo)
        setAvisoSucesso(`Entrada de +${quantidade} em "${atualizado.nome}" registrada.`)
        return { ok: true }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  /** Registra saída manual de unidades do estoque com motivo obrigatório via POST /api/produtos/:codigo/saida. */
  const darSaida = useCallback(
    async (
      codigo: string,
      quantidade: number,
      motivo: MotivoSaida,
      observacao?: string,
    ): Promise<ResultadoAcaoEstoque> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        const atualizado = await registrarSaidaEstoque(
          codigo,
          quantidade,
          motivo,
          observacao,
        )
        await recarregarTudo(busca, soEstoqueBaixo)
        setAvisoSucesso(`Saída de -${quantidade} em "${atualizado.nome}" registrada.`)
        return { ok: true }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  /** Registra conferência de inventário físico via POST /api/inventario e devolve o resultado para exibição fixa. */
  const confirmarInventario = useCallback(
    async (dados: DadosInventario): Promise<ResultadoAcaoInventario> => {
      setSalvando(true)
      setErro(null)
      setAvisoSucesso(null)
      try {
        const resposta = await registrarInventario(dados)
        await recarregarTudo(busca, soEstoqueBaixo)
        return { ok: true, inventario: resposta.inventario }
      } catch (err) {
        const msg = traduzirErro(err)
        setErro(msg)
        return { ok: false, erro: msg }
      } finally {
        setSalvando(false)
      }
    },
    [busca, recarregarTudo, soEstoqueBaixo, traduzirErro],
  )

  return {
    resumo,
    produtos,
    todosProdutosGrafico,
    movimentacoes,
    vendas,
    busca,
    soEstoqueBaixo,
    carregando,
    salvando,
    erro,
    avisoSucesso,
    recarregarTudo,
    alterarBusca,
    alternarEstoqueBaixo,
    limparMensagens,
    cadastrarProduto,
    editarProduto,
    excluirProduto,
    darEntrada,
    darSaida,
    confirmarInventario,
  }
}
