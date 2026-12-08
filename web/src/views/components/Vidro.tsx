// O filtro atua somente na camada decorativa atrás dos controles.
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
            baseFrequency=".013 .018"
            numOctaves="2"
            result="relevo"
          />
          <feDisplacementMap
            in="SourceGraphic"
            in2="relevo"
            scale="22"
            xChannelSelector="R"
            yChannelSelector="G"
          />
        </filter>
      </defs>
    </svg>
  )
}

export function Vidro() {
  return <span aria-hidden="true" className="lente-vidro" />
}
