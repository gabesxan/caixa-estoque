// verificar_resposta.mjs — confere uma resposta HTTP gravada pelo curl em test_api.sh.
// Uso: node verificar_resposta.mjs cabecalhos corpo status expressao
// Checa JSON + CORS + Content-Length e avalia a expressão escrita no próprio
// teste (nenhum dado vindo do HTTP vira código).
import { readFileSync } from 'node:fs'

const [arqCabecalhos, arqCorpo, status, expressao] = process.argv.slice(2)
const cabecalhos = readFileSync(arqCabecalhos, 'latin1').toLowerCase()
const corpo = readFileSync(arqCorpo)
const falhar = (msg) => { console.error(msg); process.exit(1) }

for (const h of ['content-type: application/json; charset=utf-8', 'access-control-allow-origin: *', 'connection: close']) {
  if (!cabecalhos.includes(h)) falhar(`cabeçalho ausente: ${h}`)
}
const linha = cabecalhos.split(/\r?\n/).find((l) => l.startsWith('content-length:'))
if (!linha || Number(linha.split(':')[1]) !== corpo.length) falhar('content-length não confere')

if (status === '204') {
  if (corpo.length !== 0) falhar('204 com corpo')
} else {
  const d = JSON.parse(corpo.toString('utf8'))
  const len = (x) => (typeof x === 'string' ? [...Buffer.from(x)].length : x.length)
  const igual = (a, b) => JSON.stringify(a) === JSON.stringify(b)
  const ok = new Function('d', 'len', 'igual', `return (${expressao || 'true'})`)(d, len, igual)
  if (!ok) falhar(`falhou: ${expressao}\n${JSON.stringify(d)}`)
}
