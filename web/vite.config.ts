import { execFile } from 'node:child_process'
import { resolve } from 'node:path'
import { defineConfig } from 'vite'

const engine = resolve('..', 'build', 'board', 'stonewall_analysis')

export default defineConfig({
  server: { host: '127.0.0.1', cors: false },
  plugins: [{
    name: 'stonewall',
    configureServer(server) {
      server.middlewares.use('/analyse', (request, response) => {
        const query = new URL(request.url ?? '/', 'http://localhost').searchParams
        const moves = query.getAll('move')
        const claims = query.getAll('claim')
        if (request.method !== 'GET' || moves.length > 1024 ||
            claims.length > 1 || (claims.length === 1 && claims[0] !== '1') ||
            moves.some(move => !/^[a-h][1-8][a-h][1-8][qrbn]?$/.test(move))) {
          response.writeHead(400).end()
          return
        }

        // Each request replays its own line. Going back a move or opening a
        // second tab can't change the position another search is using.
        const args = claims.length ? [...moves, '--claim-draw'] : moves
        const search = execFile(engine, args, { timeout: 15_000 }, (error, output) => {
          if (response.destroyed) return
          if (error) {
            response.writeHead(error.code === 1 ? 400 : 500).end()
            return
          }
          response.setHeader('Content-Type', 'application/json')
          response.end(output)
        })
        response.on('close', () => {
          if (search.exitCode === null) search.kill()
        })
      })
    },
  }],
})
