#include "chess_square.hpp"

#include <iostream>
#include <string>

int main() {
  unsigned index{0};
  for (char rank{'1'}; rank <= '8'; ++rank) {
    for (char file{'a'}; file <= 'h'; ++file) {
      const std::string text{file, rank};
      const auto square = stonewall::Square::from_algebraic(text);
      const auto indexed_square =
          stonewall::Square::from_bit_index(static_cast<int>(index));
      if (!square || square != indexed_square ||
          square->bit_index() != index || square->file() != file ||
          square->rank() != rank - '0' ||
          square->to_algebraic() != text) {
        std::cerr << "Wrong square for " << text << '\n';
        return 1;
      }
      ++index;
    }
  }

  if (stonewall::Square::from_bit_index(-1) ||
      stonewall::Square::from_bit_index(64)) {
    std::cerr << "Accepted a bit index outside the board\n";
    return 1;
  }

  for (const auto text : {"", "a", "a0", "a9", "A1", "i1", "a10"}) {
    if (stonewall::Square::from_algebraic(text)) {
      std::cerr << "Accepted invalid square '" << text << "'\n";
      return 1;
    }
  }
}
