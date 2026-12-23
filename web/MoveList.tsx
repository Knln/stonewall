import React, { useEffect, useRef } from 'react'
import { ChevronFirst, ChevronLast, ChevronLeft, ChevronRight, List, Repeat2 } from 'lucide-react'

export type Entry = { move: string, label: string }

type Props = {
  line: Entry[]
  ply: number
  go: (ply: number) => void
  isGiuocoPiano: boolean
  onFlip: () => void
}

export function MoveList({ line, ply, go, isGiuocoPiano, onFlip }: Props) {
  const history = useRef<HTMLDivElement>(null)
  useEffect(() => {
    const list = history.current!
    const current = list.querySelector<HTMLElement>('.current')
    if (!current) list.scrollTop = 0
    else list.scrollTop = current.offsetTop - list.clientHeight / 2
  }, [ply])

  return <article className="moves">
    <h2><List/>Moves <button className="icon" title="Flip board" aria-label="Flip board"
      onClick={onFlip}><Repeat2/></button></h2>
    {isGiuocoPiano && <div className="opening">Italian Game <span>Giuoco Piano</span></div>}
    <div className="history" ref={history}>
      {!line.length && <p>Make a move to start.</p>}
      {line.map((entry, i) => <React.Fragment key={i}>
        {i % 2 === 0 && <span>{1 + i / 2}.</span>}
        <button className={ply === i + 1 ? 'current' : ''} onClick={() => go(i + 1)}>
          {entry.label}
        </button>
      </React.Fragment>)}
    </div>
    <div className="controls">
      <button aria-label="First position" disabled={!ply} onClick={() => go(0)}><ChevronFirst/></button>
      <button aria-label="Previous move" disabled={!ply} onClick={() => go(ply - 1)}><ChevronLeft/></button>
      <button aria-label="Next move" disabled={ply === line.length} onClick={() => go(ply + 1)}><ChevronRight/></button>
      <button aria-label="Last position" disabled={ply === line.length} onClick={() => go(line.length)}><ChevronLast/></button>
    </div>
  </article>
}
