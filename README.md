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

The opponent looks two plies ahead. Positive scores favour White. It recognises
mate and stalemate. Repetition, move-count draws and dead positions are still to come.
