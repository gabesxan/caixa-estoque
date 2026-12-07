import { defineConfig } from 'vitest/config'
import react from '@vitejs/plugin-react'

// Configuração do Vite e do Vitest.
// O proxy encaminha /api direto para o servidor em C (sem remover o prefixo /api).
export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    proxy: {
      '/api': {
        target: 'http://127.0.0.1:8080',
        changeOrigin: true,
      },
    },
  },
  test: {
    globals: true,
    environment: 'jsdom',
    setupFiles: './src/test/setup.ts',
    css: true,
  },
})
