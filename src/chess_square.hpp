#pragma once

#include <bit>
#include <cassert>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace stonewall {

// We number the squares a1 to h1, then a2 to h2 and so on. The same number
// picks a bit in a bitboard and a row in an attack table.
using Bitboard = std::uint64_t;

class Square {
 public:
  [[nodiscard]] static constexpr std::optional<Square> from_file_rank(
      int file_index, int rank_index) noexcept {
    if (file_index < 0 || file_index >= 8 ||
        rank_index < 0 || rank_index >= 8) {
      return std::nullopt;
    }
    return Square{8 * rank_index + file_index};
  }

  [[nodiscard]] static constexpr std::optional<Square> from_algebraic(
      std::string_view coordinate) noexcept {
    if (coordinate.size() != 2) {
      return std::nullopt;
    }
    return from_file_rank(coordinate[0] - 'a', coordinate[1] - '1');
  }

  [[nodiscard]] constexpr unsigned bit_index() const noexcept {
    return bit_index_;
  }

  [[nodiscard]] constexpr Bitboard mask() const noexcept {
    return Bitboard{1} << bit_index_;
  }

  [[nodiscard]] std::string to_algebraic() const {
    return {static_cast<char>('a' + bit_index_ % 8),
            static_cast<char>('1' + bit_index_ / 8)};
  }

  constexpr bool operator==(const Square&) const = default;

 private:
  explicit constexpr Square(int square_index) noexcept
      : bit_index_{static_cast<unsigned char>(square_index)} {}

  unsigned char bit_index_;
};

inline Square PopFirstSquare(Bitboard& squares) {
  assert(squares != 0);
  const auto index = std::countr_zero(squares);
  // Subtracting one flips the lowest set bit and all the bits below it.
  // AND it with the original and we only lose the square we just visited.
  squares &= squares - 1;
  return *Square::from_file_rank(index % 8, index / 8);
}

}  // namespace stonewall
