import { Vidro } from './Vidro'
// Camada VIEW (MVC) — Painel de Resumo com 5 KPIs e gráfico Recharts de estoque por produto.

import {
  Bar,
  BarChart,
  CartesianGrid,
  Cell,
  ResponsiveContainer,
  Tooltip,
  XAxis,
  YAxis,
} from 'recharts'
import type { Produto, ResumoEstoque } from '../../models/contrato'
import { formatarCentavos } from '../../models/formatadores'
import { MaterialIcon } from './MaterialIcon'

interface ResumoPainelProps {
  resumo: ResumoEstoque
  produtos: Produto[]
}

export function ResumoPainel({ resumo, produtos }: ResumoPainelProps) {
  const dadosGrafico = produtos.slice(0, 10).map((p) => ({
    nomeCurto: p.nome.length > 16 ? `${p.nome.slice(0, 15)}…` : p.nome,
    nomeCompleto: p.nome,
    quantidade: p.quantidade,
    estoque_minimo: p.estoque_minimo,
    estoque_baixo: p.estoque_baixo,
  }))

  return (
    <>
      {resumo.gravacao_ok === false && (
        <span className="selo-baixo" role="status">
          <MaterialIcon name="warning" size={16} />
          Gravação em disco pendente
        </span>
      )}
      <section className="kpi-grade" aria-label="Indicadores do mercadinho">
        <article className="kpi-card">
          <Vidro />
          <span className="kpi-rotulo">Produtos</span>
          <span className="kpi-valor mono-num">{resumo.total_produtos}</span>
        </article>

        <article
          className={`kpi-card ${resumo.produtos_estoque_baixo > 0 ? 'alerta' : ''}`}
        >
          <Vidro />
          <span
            className="kpi-rotulo"
            style={{ display: 'inline-flex', alignItems: 'center', gap: 6 }}
          >
            {resumo.produtos_estoque_baixo > 0 && (
              <MaterialIcon name="warning" size={16} />
            )}
            Estoque baixo
          </span>
          <span className="kpi-valor mono-num">{resumo.produtos_estoque_baixo}</span>
        </article>

        <article className="kpi-card">
          <Vidro />
          <span className="kpi-rotulo">Valor em estoque (venda)</span>
          <span className="kpi-valor mono-num">
            {formatarCentavos(resumo.valor_estoque_centavos)}
          </span>
          <strong>
            A custo: {formatarCentavos(resumo.valor_estoque_custo_centavos)}
          </strong>
          {resumo.produtos_sem_custo > 0 && (
            <small>
              Sem custo informado: {resumo.produtos_sem_custo}. Fora do valor a custo.
            </small>
          )}
        </article>

        <article className="kpi-card">
          <Vidro />
          <span className="kpi-rotulo">Vendas</span>
          <span className="kpi-valor mono-num">{resumo.total_vendas}</span>
        </article>

        <article className="kpi-card">
          <Vidro />
          <span className="kpi-rotulo">Faturamento</span>
          <span className="kpi-valor mono-num">
            {formatarCentavos(resumo.faturamento_centavos)}
          </span>
        </article>
      </section>

      <section className="card-painel" aria-label="Gráfico de quantidade por produto">
        <div className="painel-cabecalho">
          <h2 className="painel-titulo">Quantidade em estoque por produto</h2>
          <div className="legenda-grafico">
            <span className="legenda-item">
              <span
                className="legenda-ponto"
                style={{ backgroundColor: '#16a34a' }}
                aria-hidden="true"
              />
              Estoque OK
            </span>
            <span className="legenda-item">
              <span
                className="legenda-ponto"
                style={{ backgroundColor: '#f97316' }}
                aria-hidden="true"
              />
              Estoque baixo
            </span>
          </div>
        </div>

        {dadosGrafico.length === 0 ? (
          <div className="estado-vazio">
            Nenhum produto cadastrado ainda para exibir no gráfico.
          </div>
        ) : (
          <div style={{ width: '100%', height: 340 }}>
            <ResponsiveContainer width="100%" height="100%">
              <BarChart
                data={dadosGrafico}
                margin={{ top: 10, right: 16, left: 0, bottom: 16 }}
              >
                <CartesianGrid strokeDasharray="4 4" stroke="#ded9ce" vertical={false} />
                <XAxis
                  dataKey="nomeCurto"
                  tick={{ fill: '#16161a', fontSize: 12, fontWeight: 600 }}
                  axisLine={{ stroke: '#16161a' }}
                  tickLine={false}
                />
                <YAxis
                  allowDecimals={false}
                  tick={{ fill: '#4a4a55', fontSize: 12, fontFamily: 'JetBrains Mono' }}
                  axisLine={{ stroke: '#16161a' }}
                  tickLine={false}
                />
                <Tooltip
                  cursor={{ fill: 'rgba(22, 163, 74, 0.08)' }}
                  contentStyle={{
                    backgroundColor: '#ffffff',
                    border: '2px solid #16161a',
                    borderRadius: '10px',
                    fontFamily: 'Plus Jakarta Sans, sans-serif',
                    fontWeight: 600,
                  }}
                  formatter={(valor) => [`${valor ?? 0} un.`, 'Em estoque']}
                  labelFormatter={(_, payload) =>
                    payload?.[0]?.payload?.nomeCompleto ?? ''
                  }
                />
                <Bar dataKey="quantidade" radius={[8, 8, 0, 0]} maxBarSize={56}>
                  {dadosGrafico.map((item) => (
                    <Cell
                      key={item.nomeCompleto}
                      fill={item.estoque_baixo ? '#f97316' : '#16a34a'}
                    />
                  ))}
                </Bar>
              </BarChart>
            </ResponsiveContainer>
          </div>
        )}
      </section>
    </>
  )
}
