import { defineConfig } from 'vitest/config'

// Configuração dos testes unitários e de integração (Vitest + jsdom).
export default defineConfig({
  test: {
    globals: true,
    environment: 'jsdom',
    setupFiles: './src/test/setup.ts',
    css: true,
  },
})
