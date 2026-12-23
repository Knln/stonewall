import React, { useEffect, useState } from 'react'
import { createRoot } from 'react-dom/client'
import { ArrowLeftRight, ArrowRight, Bot, Cpu, MousePointer2, Plus, Swords, X } from 'lucide-react'
import { Board, moveNotation, type Position } from './Board'
import { Piece } from './Piece'
import { MoveList, type Entry } from './MoveList'
import './style.css'

const giuocoPiano: Entry[] = [
  { move: 'e2e4', label: 'e4' }, { move: 'e7e5', label: 'e5' },
  { move: 'g1f3', label: 'Nf3' }, { move: 'b8c6', label: 'Nc6' },
  { move: 'f1c4', label: 'Bc4' }, { move: 'f8c5', label: 'Bc5' },
]
const exampleLine: Entry[] = [
  ...giuocoPiano,
  { move: 'c2c3', label: 'c3' }, { move: 'g8f6', label: 'Nf6' },
]
const initial: Position = {
  board: 'RNBQKBNRPPPPPPPP................................pppppppprnbqkbnr',
  best: '', moves: [], check: false, score: 0,
}

type Side = 'White' | 'Black'

function Player({ side, engine, active }: { side: Side, engine: Side | null, active: boolean }) {
  return <div className="player">
    <span className={'avatar ' + side}>
      {engine === side ? <Bot size={22}/> : <Piece symbol={side === 'White' ? 'N' : 'n'} />}
    </span>
    {engine ? (engine === side ? 'Stonewall' : 'You') : side}
    {active && <span className="turn"><i/>{side} to move</span>}
  </div>
}

function App() {
  const [line, setLine] = useState(exampleLine)
  const [gameId, resetBoard] = useState(0)
  const [ply, go] = useState(line.length)
  const [engine, setEngine] = useState<Side | null>(null)
  const [dialog, showDialog] = useState(false)
  const [flipped, flip] = useState(false)
  const [hint, showHint] = useState(true)
  const [error, setError] = useState(false)
  const [retry, refresh] = useState(0)
  const [result, setResult] = useState({key: '-', position: initial})
  const key = line.slice(0, ply).map(entry => 'move=' + entry.move).join('&')
  const {position} = result
  const ready = key === result.key
  const sideToMove = ply % 2 ? 'Black' : 'White'
  const gameOver = ready && position.moves.length === 0
  const reviewingGame = engine !== null && ply < line.length
  const engineToMove = engine === sideToMove && !reviewingGame && !gameOver
  const score = position.score / 100
  const evaluation = Math.abs(score) >= 300 ? (score > 0 ? '+M' : '−M')
    : (score > 0 ? '+' : '') + score.toFixed(2)

  function play(move: string) {
    setLine([...line.slice(0, ply), {move, label: moveNotation(position, move)}])
    go(ply + 1)
  }

  function start(opponent: Side | null) {
    resetBoard(id => id + 1)
    setEngine(opponent)
    flip(opponent === 'White')
    showHint(!opponent)
    showDialog(false)
    setLine([])
    go(0)
  }

  useEffect(() => {
    const controller = new AbortController()
    setError(false)
    fetch('/analyse?' + key, {signal: controller.signal})
      .then(response => {
        if (!response.ok) throw Error()
        return response.json()
      })
      .then(position => {
        if (controller.signal.aborted) return
        setResult({key, position})
        if (position.check && ply) setLine(entries => entries.map((entry, i) =>
          i === ply - 1 ? {...entry, label: entry.label.replace(/[+#]$/, '') +
            (position.moves.length ? '+' : '#')} : entry))
      })
      .catch(() => { if (!controller.signal.aborted) setError(true) })
    return () => controller.abort()
  }, [key, retry])

  useEffect(() => {
    if (!ready || !engineToMove || dialog) return
    const timer = setTimeout(() => play(position.best), 480)
    return () => clearTimeout(timer)
  }, [ready, engineToMove, dialog, position, ply])

  useEffect(() => {
    function navigate(e: KeyboardEvent) {
      if (e.key === 'Escape') showDialog(false)
      if (dialog) return
      if (e.key === 'ArrowLeft') go(p => Math.max(0, p - 1))
      if (e.key === 'ArrowRight') go(p => Math.min(line.length, p + 1))
    }
    window.addEventListener('keydown', navigate)
    return () => window.removeEventListener('keydown', navigate)
  }, [line.length, dialog])

  const top = flipped ? 'White' : 'Black'
  const bottom = flipped ? 'Black' : 'White'
  const advantage = Math.min(96, Math.max(4, 50 + score * 8))
  const isGiuocoPiano = ply >= giuocoPiano.length &&
    giuocoPiano.every((entry, index) => line[index].move === entry.move)

  function analysisStatus() {
    if (!ready) return 'Analysing…'
    if (gameOver) return position.check ? 'Checkmate' : 'Stalemate'
    if (engineToMove) return 'Thinking…'
    if (position.check) return 'Check'
    if (Math.abs(score) < 0.3) return 'Equal position'
    return score > 0 ? 'White is better' : 'Black is better'
  }

  return <>
    <header><nav>
      <div className="brand"><Piece symbol="R"/>Stonewall</div>
      <span className="subtitle">{engine ? 'Play engine' : 'Analysis board'}</span>
      <button title="New board" onClick={() => start(null)}><Plus/>New board</button>
      <button className="primary" onClick={() => showDialog(true)}><Swords/>Play engine</button>
    </nav></header>
    <main>
      <section className="game">
        <Player side={top} engine={engine} active={!gameOver && sideToMove === top}/>
        <div className="rail" title={'White evaluation ' + evaluation}>
          <div style={{height: advantage + '%', [flipped ? 'top' : 'bottom']: 0}} />
        </div>
        <Board key={gameId + result.key} position={position} flipped={flipped}
          disabled={!ready || engineToMove || reviewingGame || gameOver} play={play}
          last={line[ply - 1]?.move} hint={hint && ready}/>
        <Player side={bottom} engine={engine} active={!gameOver && sideToMove === bottom}/>
      </section>
      <aside>
        <article className="analysis">
          <h2><Cpu/>Stonewall<span className="depth">Depth 2</span></h2>
          <div className="score"><strong>{ready ? evaluation : '…'}</strong>
            {error ? <button onClick={() => refresh(retry + 1)}>Retry analysis</button>
              : analysisStatus()}
          </div>
          <div className="suggestion">
            <span>Best move</span>
            {ready && position.best && (!engine || hint) && <b>{position.best.slice(0,2)} <ArrowRight/> {position.best.slice(2)}</b>}
            <button role="switch" aria-label="Show best move arrow" aria-checked={hint}
              onClick={() => showHint(!hint)} />
          </div>
        </article>
        <MoveList line={line} ply={ply} go={go} isGiuocoPiano={isGiuocoPiano} onFlip={() => flip(!flipped)} />
        {engine ? <button onClick={() => {setEngine(null); showHint(true)}}><ArrowLeftRight/>Analyse this game</button>
          : <footer><MousePointer2/>Right-drag to draw arrows</footer>}
      </aside>
    </main>
    {dialog && <div className="overlay" onClick={() => showDialog(false)}>
      <article role="dialog" aria-modal="true" aria-label="Play engine" onClick={e => e.stopPropagation()}>
        <h2>Play Stonewall<button className="icon" aria-label="Close" onClick={() => showDialog(false)}><X/></button></h2>
        <p>Choose a colour to start a new game.</p>
        <div className="choices">{(['White','Black'] as const).map(side =>
          <button key={side} onClick={() => start(side === 'White' ? 'Black' : 'White')}>
            <Piece symbol={side === 'White' ? 'K' : 'k'}/>{side}
          </button>)}</div>
      </article>
    </div>}
  </>
}
createRoot(document.getElementById('root')!).render(<App/>)
