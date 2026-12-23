import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import test from 'node:test'

function analyse(...moves) {
  const json = execFileSync('../build/board/stonewall_analysis', moves, {encoding: 'utf8'})
  return JSON.parse(json)
}

test('the board starts at a1 and the suggested reply is playable', () => {
  const start = analyse()
  assert.equal(start.board, 'RNBQKBNRPPPPPPPP' + '.'.repeat(32) + 'pppppppprnbqkbnr')
  assert.equal(start.moves.length, 20)
  assert.ok(start.moves.includes(start.best))
  const next = analyse(start.best)
  assert.ok(next.moves.includes(next.best))
  assert.notEqual(next.board, start.board)
})

test('Black takes mate in one and White has no reply', () => {
  const line = ['f2f3', 'e7e5', 'g2g4']
  const black = analyse(...line)
  assert.equal(black.best, 'd8h4')
  assert.ok(black.score < 0)
  const mate = analyse(...line, black.best)
  assert.equal(mate.check, true)
  assert.deepEqual(mate.moves, [])
  assert.equal(mate.best, '')
  assert.ok(mate.score < 0)
})

test('an illegal move rejects the line', () => {
  assert.throws(() => analyse('e2e5'), {status: 1})
})
