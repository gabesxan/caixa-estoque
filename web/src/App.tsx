import { OpticaDoVidro } from './views/components/Vidro'
// Raiz da aplicação — Roteamento (/ e /gerente), Radix Themes e respeito a prefers-reduced-motion.

import { BrowserRouter, Navigate, Route, Routes } from 'react-router-dom'
import { Theme } from '@radix-ui/themes'
import { MotionConfig } from 'motion/react'
import { GerentePage } from './views/pages/GerentePage'
import { TotemPage } from './views/pages/TotemPage'

export function App() {
  return (
    <Theme accentColor="green" grayColor="sand" radius="medium" appearance="light">
      <MotionConfig reducedMotion="user">
        <OpticaDoVidro />
        <BrowserRouter>
          <Routes>
            <Route path="/" element={<TotemPage />} />
            <Route path="/gerente" element={<GerentePage />} />
            <Route path="*" element={<Navigate to="/" replace />} />
          </Routes>
        </BrowserRouter>
      </MotionConfig>
    </Theme>
  )
}
