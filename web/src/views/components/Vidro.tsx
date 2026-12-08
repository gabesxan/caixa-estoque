// Vidro.tsx — VIEW: o efeito de "vidro líquido" (liquid glass).
//
// Como funciona, em duas peças:
//   1. <OpticaDoVidro /> desenha UMA vez, escondido, um SVG com dois filtros:
//      - "lente-bip": gera um relevo de ruído (feTurbulence) e usa esse relevo
//        para empurrar os pixels do fundo (feDisplacementMap). É isso que faz o
//        fundo parecer "entortado" por uma lente, e não só desfocado.
//      - "fusao-bip": desfoca e depois aumenta muito o contraste do canal alfa;
//        duas formas próximas parecem se fundir como gotas (efeito "goo"),
//        usado no indicador líquido das abas.
//   2. <Vidro /> é só uma camada decorativa colocada atrás do conteúdo. O CSS
//      (styles/vidro.css) aplica nela backdrop-filter: url(#lente-bip).
//      Navegadores sem suporte ficam com um desfoque simples.
//
// As duas peças têm aria-hidden: leitores de tela ignoram a decoração, e o
// texto e os botões continuam em cima, nítidos e clicáveis.
export function OpticaDoVidro() {
  return (
    <svg className="optica-vidro" aria-hidden="true" focusable="false">
      <defs>
        <filter id="fusao-bip" x="-100%" width="300%" y="-45%" height="190%">
          <feGaussianBlur stdDeviation="3" />
          <feColorMatrix
            type="matrix"
            values="1 0 0 0 0  0 1 0 0 0  0 0 1 0 0  0 0 0 18 -8"
          />
        </filter>
        <filter id="lente-bip" colorInterpolationFilters="sRGB">
          <feTurbulence
            type="fractalNoise"
            baseFrequency=".008 .012"
            numOctaves="2"
            seed="7"
            result="ruido"
          />
          <feGaussianBlur in="ruido" stdDeviation="1.8" result="relevo" />
          <feDisplacementMap
            in="SourceGraphic"
            in2="relevo"
            scale="44"
            xChannelSelector="R"
            yChannelSelector="G"
          />
        </filter>
      </defs>
    </svg>
  )
}

// Camada decorativa de vidro: o componente pai deve ter position: relative.
export function Vidro() {
  return <span aria-hidden="true" className="lente-vidro" />
}
