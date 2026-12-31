import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import test from 'node:test'

function analyse(...moves) {
  const json = execFileSync('../build/board/stonewall_analysis', moves, {encoding: 'utf8'})
  return JSON.parse(json)
}

test('the board starts at a1 and the suggested reply is playable', () => {
  const start = analyse()
  assert.equal(start.outcome, 'ongoing')
  assert.equal(start.board, 'RNBQKBNRPPPPPPPP' + '.'.repeat(32) + 'pppppppprnbqkbnr')
  assert.equal(start.moves.length, 20)
  assert.ok(start.moves.includes(start.best))
  const next = analyse(start.best)
  assert.ok(next.moves.includes(next.best))
  assert.notEqual(next.board, start.board)
})

test('five-ply PeSTO search after e4 reports the score from White’s side', () => {
  const afterE4 = analyse('e2e4')
  assert.equal(afterE4.best, 'b8c6')
  assert.equal(afterE4.score, -87)
  assert.equal(afterE4.board,
    'RNBQKBNRPPPP.PPP' + '........' + '....P...' + '.'.repeat(16) + 'pppppppprnbqkbnr')
})

test('Black takes mate in one and White has no reply', () => {
  const line = ['f2f3', 'e7e5', 'g2g4']
  const black = analyse(...line)
  assert.equal(black.best, 'd8h4')
  assert.ok(black.score < 0)
  const mate = analyse(...line, black.best)
  assert.equal(mate.outcome, 'checkmate')
  assert.equal(mate.check, true)
  assert.deepEqual(mate.moves, [])
  assert.equal(mate.best, '')
  assert.ok(mate.score < 0)
})

test('a third repetition allows a claim and a fifth ends the game', () => {
  const cycle = ['g1f3', 'g8f6', 'f3g1', 'f6g8']
  const beforeThird = [...cycle, ...cycle.slice(0, -1)]
  const aboutToRepeat = analyse(...beforeThird)
  assert.deepEqual(aboutToRepeat.drawClaim,
    {reason: 'threefold-repetition', move: 'f6g8'})
  const intendedMoveClaim = analyse(...beforeThird, '--claim-draw')
  assert.equal(intendedMoveClaim.outcome, 'threefold-repetition')
  assert.equal(intendedMoveClaim.board, aboutToRepeat.board)
  assert.equal(intendedMoveClaim.score, 0)
  assert.equal(intendedMoveClaim.best, '')
  assert.deepEqual(intendedMoveClaim.moves, [])
  const third = analyse(...cycle, ...cycle)
  assert.equal(third.outcome, 'ongoing')
  assert.deepEqual(third.drawClaim, {reason: 'threefold-repetition', move: null})
  assert.ok(third.moves.length)
  assert.equal(analyse(...cycle, ...cycle, '--claim-draw').outcome, 'threefold-repetition')
  assert.throws(() => analyse('--claim-draw'), {status: 1})

  const fifthLine = [...cycle, ...cycle, ...cycle, ...cycle]
  const fifth = analyse(...fifthLine)
  assert.equal(fifth.outcome, 'fivefold-repetition')
  assert.equal(fifth.score, 0)
  assert.equal(fifth.best, '')
  assert.deepEqual(fifth.moves, [])
  assert.equal(fifth.drawClaim, null)
  assert.throws(() => analyse(...fifthLine, 'e2e4'), {status: 1})
  assert.throws(() => analyse(...fifthLine, '--claim-draw'), {status: 1})
})

test('an illegal move rejects the line', () => {
  assert.throws(() => analyse('e2e5'), {status: 1})
})

test('search claims a draw when behind and plays on when ahead', () => {
  const bishopSacrifice = ['e2e4', 'd7d5', 'f1b5', 'c7c6', 'b5c6', 'b7c6']
  const cycle = ['g1f3', 'g8f6', 'f3g1', 'f6g8']
  assert.ok(analyse(...bishopSacrifice).score < 0)
  const repeatedLine = [...bishopSacrifice, ...cycle, ...cycle]
  const white = analyse(...repeatedLine)
  assert.equal(white.score, 0)
  assert.equal(white.bestClaimsDraw, true)

  const black = analyse(...repeatedLine, 'g1f3')
  assert.equal(black.drawClaim?.reason, 'threefold-repetition')
  assert.equal(black.bestClaimsDraw, false)
  assert.ok(black.score < 0)
  assert.ok(black.moves.includes(black.best))
})
