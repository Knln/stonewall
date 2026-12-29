#ifndef STONEWALL_SRC_POSITION_CHESS_SQUARE_HPP_
#define STONEWALL_SRC_POSITION_CHESS_SQUARE_HPP_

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
  [[nodiscard]] static constexpr std::optional<Square> FromBitIndex(
      int bit_index) noexcept {
    if (bit_index < 0 || bit_index >= 64) {
      return std::nullopt;
    }
    return Square{bit_index};
  }

  // Board loops start at zero. On the board, rank labels start at one.
  [[nodiscard]] static constexpr std::optional<Square> FromFileRank(
      int file_index, int rank_index) noexcept {
    if (file_index < 0 || file_index >= 8 || rank_index < 0 ||
        rank_index >= 8) {
      return std::nullopt;
    }
    return Square{8 * rank_index + file_index};
  }

  [[nodiscard]] static constexpr std::optional<Square> FromCoordinates(
      char file, int rank) noexcept {
    if (rank < 1 || rank > 8) {
      return std::nullopt;
    }
    return FromFileRank(file - 'a', rank - 1);
  }

  [[nodiscard]] static constexpr std::optional<Square> FromAlgebraic(
      std::string_view coordinate) noexcept {
    if (coordinate.size() != 2) {
      return std::nullopt;
    }
    return FromCoordinates(coordinate[0], coordinate[1] - '0');
  }

  [[nodiscard]] constexpr unsigned bit_index() const noexcept {
    return bit_index_;
  }

  [[nodiscard]] constexpr Bitboard mask() const noexcept {
    return Bitboard{1} << bit_index_;
  }

  // Use the board labels for chess rules. For example, e2 is file 'e', rank 2.
  [[nodiscard]] constexpr char file() const noexcept {
    return static_cast<char>('a' + bit_index_ % 8);
  }

  [[nodiscard]] constexpr int rank() const noexcept {
    return 1 + bit_index_ / 8;
  }

  [[nodiscard]] std::string ToAlgebraic() const {
    return {file(), static_cast<char>('0' + rank())};
  }

  constexpr bool operator==(const Square&) const = default;

 private:
  explicit constexpr Square(int square_index) noexcept
      : bit_index_{static_cast<unsigned char>(square_index)} {}

  unsigned char bit_index_;
};

inline Square PopFirstSquare(Bitboard& squares) {
  assert(squares != 0);
  const int bit_index = std::countr_zero(squares);
  // Subtracting one flips the lowest set bit and all the bits below it.
  // AND it with the original and we only lose the square we just visited.
  squares &= squares - 1;
  return *Square::FromBitIndex(bit_index);
}

}  // namespace stonewall

#endif  // STONEWALL_SRC_POSITION_CHESS_SQUARE_HPP_
