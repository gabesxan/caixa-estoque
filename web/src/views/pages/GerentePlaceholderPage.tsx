// Camada VIEW (MVC) — Placeholder honesto para a rota /gerente (implementada na Fatia F2).

import { Link } from 'react-router-dom'
import { MaterialIcon } from '../components/MaterialIcon'

export function GerentePlaceholderPage() {
  return (
    <div className="totem-shell">
      <header className="totem-topo">
        <div className="marca-bip">
          <span className="marca-bip-logo">
            <span className="marca-bip-carimbo">Bip!</span>
          </span>
          <span className="marca-bip-sub">Área do Gerente</span>
        </div>

        <Link to="/" className="link-gerente">
          <MaterialIcon name="arrow_back" size={18} />
          <span>Voltar ao caixa</span>
        </Link>
      </header>

      <main className="tela-inicio">
        <section className="card-inicio">
          <span className="selo-inicio">
            <MaterialIcon name="inventory_2" size={18} />
            Em construção — Fatia F2
          </span>
          <h1 className="titulo-inicio">Gestão de Estoque</h1>
          <p className="subtitulo-inicio">
            Cadastro de produtos, entradas e saídas, alertas de estoque baixo, movimentações
            e painel de resumo entram na próxima fatia (F2).
          </p>
          <Link to="/" className="btn-primario-grande" style={{ textDecoration: 'none' }}>
            <MaterialIcon name="store" size={22} />
            Voltar ao totem
          </Link>
        </section>
      </main>
    </div>
  )
}
