import React, { useState } from 'react'
import { Piece } from './Piece'

export type Position = {
  board: string
  moves: string[]
  check: boolean
  best: string
  score: number
}

const files = 'abcdefgh'
const squares = Array.from({length: 64}, (_, i) => files[i % 8] + (1 + Math.floor(i / 8)))
const names: Record<string, string> = {
  r: 'rook', p: 'pawn', n: 'knight', k: 'king', q: 'queen', b: 'bishop',
}

export function notation(position: Position, move: string) {
  const from = move.slice(0, 2)
  const to = move.slice(2, 4)
  const piece = position.board[squares.indexOf(from)].toUpperCase()
  if (piece === 'K' && Math.abs(files.indexOf(from[0]) - files.indexOf(to[0])) === 2) {
    return to[0] === 'g' ? 'O-O' : 'O-O-O'
  }
  const capture = position.board[squares.indexOf(to)] !== '.' || (piece === 'P' && from[0] !== to[0])
  const others = position.moves.filter(m => m.slice(2, 4) === to && !m.startsWith(from) &&
    position.board[squares.indexOf(m.slice(0, 2))].toUpperCase() === piece)
  let prefix = piece === 'P' ? (capture ? from[0] : '') : piece
  if (others.length && piece !== 'P') {
    prefix += !others.some(m => m[0] === from[0]) ? from[0]
      : !others.some(m => m[1] === from[1]) ? from[1] : from
  }
  return prefix + (capture ? 'x' : '') + to + (move[4] ? '=' + move[4].toUpperCase() : '')
}

type Props = {
  position: Position
  flipped: boolean
  last?: string
  hint: boolean
  disabled: boolean
  play: (move: string) => void
}

export function Board({ position, flipped, last, hint, disabled, play }: Props) {
  const [selected, select] = useState('')
  const [arrows, setArrows] = useState<string[]>([])
  const [promotion, promote] = useState<string[]>([])
  const [press, setPress] = useState('')
  const order = squares.map((_, i) => squares[i ^ (flipped ? 7 : 56)])
  const legal = (from: string) => position.moves.some(m => m.startsWith(from))

  function choose(from: string, to: string) {
    setArrows([])
    if (disabled) return
    const options = position.moves.filter(m => m.startsWith(from + to))
    if (from && options.length) {
      if (options.length > 1) promote(options)
      else play(options[0])
      select('')
    } else select(legal(to) && to !== selected ? to : '')
  }

  function arrow(move: string, colour: string) {
    const start = order.indexOf(move.slice(0, 2))
    const end = order.indexOf(move.slice(2, 4))
    const dx = (end % 8 - start % 8) * 100
    const dy = (Math.floor(end / 8) - Math.floor(start / 8)) * 100
    const length = Math.hypot(dx, dy)
    const angle = Math.atan2(dy, dx) * 180 / Math.PI
    return <g key={colour + move} fill={colour} opacity=".86"
      transform={`translate(${start % 8 * 100 + 50} ${Math.floor(start / 8) * 100 + 50}) rotate(${angle})`}>
      <rect x="12" y="-9" width={length - 48} height="18" rx="8" />
      <path d={`M${length - 45} -25 l43 25 -43 25 Z`} />
    </g>
  }

  return <div className="board" onContextMenu={e => e.preventDefault()}>
    {order.map((square, i) => {
      const symbol = position.board[squares.indexOf(square)]
      const occupied = symbol !== '.'
      const target = selected && position.moves.some(m => m.startsWith(selected + square))
      const active = selected === square || last?.slice(0, 2) === square || last?.slice(2, 4) === square
      const colour = symbol === symbol.toLowerCase() ? 'Black' : 'White'
      const label = occupied ? colour + ' ' + names[symbol.toLowerCase()] : 'empty'
      return <button key={square} aria-label={square + ' ' + label}
        className={`tile ${(i + Math.floor(i / 8)) % 2 ? 'green' : ''} ${active ? 'active' : ''}`}
        onPointerDown={e => {
          setPress(square)
          if (e.currentTarget.hasPointerCapture(e.pointerId)) e.currentTarget.releasePointerCapture(e.pointerId)
        }}
        onPointerCancel={() => setPress('')}
        onPointerUp={e => {
          setPress('')
          if (!press) return
          if (e.button === 2) {
            const mark = press + square
            setArrows(press === square ? [] : arrows.includes(mark)
              ? arrows.filter(a => a !== mark) : [...arrows, mark])
          } else if (e.button === 0) choose(press === square ? selected : press, square)
        }}
        onClick={e => { if (e.detail === 0) choose(selected, square) }}>
        {i % 8 === 0 && <small>{square[1]}</small>}
        {i >= 56 && <small className="file">{square[0]}</small>}
        {occupied && <Piece symbol={symbol} />}
        {target && <span className={occupied ? 'capture' : 'dot'} />}
      </button>
    })}
    <svg className="arrows" viewBox="0 0 800 800">
      {hint && !selected && position.best && arrow(position.best, '#1679f5')}
      {arrows.map(m => arrow(m, '#ef8c19'))}
    </svg>
    {promotion.length > 0 && <div className="promotion" onClick={() => promote([])}>
      {promotion.map(m => <button key={m} aria-label={'Promote to ' + names[m[4]]} onClick={() => play(m)}>
        <Piece symbol={m[3] === '8' ? m[4].toUpperCase() : m[4]} />
      </button>)}
    </div>}
  </div>
}
