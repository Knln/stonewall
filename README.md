# Stonewall

C++23 chess engine. 

Stonewall is named after my personal favourite black defence to play.

## Build and run

Use CMake 3.20+, Ninja and a C++23 compiler.

```sh
cmake --preset ninja-debug
cmake --build --preset ninja-debug
ctest --preset ninja-debug
./build/ninja-debug/stonewall --board
```

Use `ninja-release` for an optimised build or `ninja-profile` for one with debug symbols.

## Verify move generation

Use the release build for deeper counts. Perft counts legal move sequences.
Divide groups the same count by first move. Follow a branch by playing that
move and reducing the depth by one.

```sh
cmake --preset ninja-release
cmake --build --preset ninja-release
ctest --preset ninja-release -R '^(perft|legal_moves|board)$'
./build/ninja-release/stonewall --perft 5
./build/ninja-release/stonewall --divide 3
./build/ninja-release/stonewall --divide 2 e2e4
./build/ninja-release/stonewall --perft 4 --fen '8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1'
```

Expect 4,865,609 from the start at depth five. At depth three, 600 of the
8,902 lines start with e2e4. The rook endgame has 43,238 lines at depth four.
See the [reference positions](https://www.chessprogramming.org/Perft_Results).

## Local board

Use Node.js 22.12+ with npm and the C++ tools above. From the project root run

```sh
cd web
npm ci
npm run dev
```

Open the local URL Vite prints. The command builds `stonewall_analysis` in
`build/board`. Restart it after changing C++.

- **New board** starts from the initial position. Click two squares or drag a piece.
- Right-drag to draw an arrow. Click a square to clear the arrows.
- Use the left and right keys to review moves. Playing from an earlier position in analysis replaces the rest of the line.
- **Play engine** starts a game as White or Black. Use **Analyse this game** to take over both sides.
- **Claim draw** appears when you can claim threefold repetition or the 50-move rule.

The opponent looks five plies ahead and uses PeSTO to score the resulting
positions. Positive scores on the board favour White. The board and
engine recognise mate, stalemate, fivefold repetition and the 75-move rule.
We also recognise insufficient material and locked pawn endings where neither
king can reach a capture. If every legal move is a capture that leaves one of
those endings, the game is already drawn. We can still miss other dead positions.
