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
