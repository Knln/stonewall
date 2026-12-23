import React from 'react'

const shapes: Record<string, React.ReactNode> = {
  p: <path d="M15 39Q16 33 24 30C12 16 24 8 32 8S52 16 40 30Q48 33 49 44L15 44Z" />,
  r: <>
    <path d="M16 44L20 23L12 17V7H21V14H27V7H37V14H43V7H52V17L44 23L48 44Z" />
    <path d="M20 23H44M19 28H45M18 40H46" />
  </>,
  n: <>
    <path d="M14 46Q15 39 28 33Q35 30 34 23L26 30L16 35Q11 38 7 29L19 13L18 5L28 10L35 6L36 11Q54 16 53 46Z" />
    <path d="M37 16Q48 24 46 40M13 30L14 29" />
    <circle cx="24" cy="19" r="1.5" fill="currentColor" />
  </>,
  b: <>
    <circle cx="32" cy="8" r="4" />
    <path d="M17 44Q29 39 21 35Q9 26 32 11Q55 26 43 35Q35 39 47 44Z" />
    <path d="M23 36H41M39 17L30 27M28 39H36" />
  </>,
  q: <>
    <path d="M17 39L8 17L22 27L20 11L29 24L32 8L35 24L44 11L42 27L56 17L47 39V45H17Z" />
    {[8,20,32,44,56].map((x,i) => <circle key={x} cx={x} cy={[15,10,7,10,15][i]} r="3" />)}
    <path d="M17 39Q32 34 47 39M17 44Q32 39 47 44" />
  </>,
  k: <>
    <path d="M32 4V17M26 9H38" strokeWidth="4" />
    <path d="M18 45L16 37C-1 21 18 14 25 23Q32 4 39 23C46 14 65 21 48 37L46 45Z" />
    <path d="M25 23L32 35L39 23M16 37Q32 31 48 37M18 42Q32 36 46 42" />
  </>,
}

export function Piece({ symbol }: { symbol: string }) {
  const type = symbol.toLowerCase()
  const black = type === symbol
  return <svg aria-hidden viewBox="0 0 64 64" fill={black ? '#22262b' : '#fffdf6'}
    stroke={black ? '#101317' : '#202329'} color={black ? '#fafafa' : '#202329'}
    strokeWidth="2.4" strokeLinejoin="round" strokeLinecap="round">
    <g className={black ? 'dark-piece' : ''}>
      {shapes[type]}
      <path d="M16 44H48L52 51Q57 52 56 57H8Q7 52 12 51Z" />
      <path d="M12 51H52" />
    </g>
  </svg>
}
