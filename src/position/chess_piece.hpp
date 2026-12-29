#ifndef STONEWALL_SRC_POSITION_CHESS_PIECE_HPP_
#define STONEWALL_SRC_POSITION_CHESS_PIECE_HPP_

#include <optional>
#include <string_view>

namespace stonewall {

enum class Colour { kWhite, kBlack };
enum class PieceType { kPawn, kKnight, kBishop, kRook, kQueen, kKing };

constexpr Colour Opposite(Colour colour) {
  return colour == Colour::kWhite ? Colour::kBlack : Colour::kWhite;
}

struct Piece {
  Colour colour;
  PieceType type;

  [[nodiscard]] static constexpr std::optional<Piece> FromFenSymbol(
      char symbol) {
    const auto piece_colour = symbol >= 'a' ? Colour::kBlack : Colour::kWhite;
    const auto type_index = FenSymbols(piece_colour).find(symbol);
    if (type_index == std::string_view::npos) {
      return std::nullopt;
    }
    return Piece{piece_colour, static_cast<PieceType>(type_index)};
  }

  [[nodiscard]] constexpr char fen_symbol() const {
    return FenSymbols(colour)[static_cast<unsigned>(type)];
  }

 private:
  // The symbols follow PieceType order so we can use the same lookup both ways.
  [[nodiscard]] static constexpr std::string_view FenSymbols(
      Colour piece_colour) {
    return piece_colour == Colour::kWhite ? "PNBRQK" : "pnbrqk";
  }
};

}  // namespace stonewall

#endif  // STONEWALL_SRC_POSITION_CHESS_PIECE_HPP_
