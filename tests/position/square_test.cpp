#include "position/chess_square.hpp"

#include <initializer_list>
#include <iostream>
#include <string>

using stonewall::Square;

int main() {
  unsigned bit_index = 0;
  for (char rank{'1'}; rank <= '8'; ++rank) {
    for (char file{'a'}; file <= 'h'; ++file) {
      const std::string coordinate{file, rank};
      const auto square = Square::FromAlgebraic(coordinate);
      const auto square_by_index =
          Square::FromBitIndex(static_cast<int>(bit_index));
      if (!square || square != square_by_index ||
          square->bit_index() != bit_index || square->file() != file ||
          square->rank() != rank - '0' || square->ToAlgebraic() != coordinate) {
        std::cerr << "Wrong square for " << coordinate << '\n';
        return 1;
      }
      ++bit_index;
    }
  }

  if (Square::FromBitIndex(-1) || Square::FromBitIndex(64)) {
    std::cerr << "Accepted a bit index outside the board\n";
    return 1;
  }

  for (const auto coordinate : {"", "a", "a0", "a9", "A1", "i1", "a10"}) {
    if (Square::FromAlgebraic(coordinate)) {
      std::cerr << "Accepted invalid square '" << coordinate << "'\n";
      return 1;
    }
  }
}
