#include "chess_move.h"

namespace stonewall {

std::optional<Move> Move::FromUci(
    std::string_view uci, const Position& position) {
  if (uci.size() != 4 && uci.size() != 5) {
    return std::nullopt;
  }

  const auto from = Square::from_algebraic(uci.substr(0, 2));
  const auto to = Square::from_algebraic(uci.substr(2, 2));
  if (!from || !to || from == to) {
    return std::nullopt;
  }

  const auto piece = position.piece_on(*from);
  if (!piece || piece->colour != position.side_to_move) {
    return std::nullopt;
  }

  const auto target = position.piece_on(*to);
  if (target &&
      (target->colour == piece->colour || target->type == PieceType::king)) {
    return std::nullopt;
  }

  const bool is_white = piece->colour == Colour::white;
  if (piece->type == PieceType::pawn &&
      to->rank() == PromotionRank(piece->colour)) {
    if (uci.size() != 5 || from->rank() != (is_white ? 7 : 2)) {
      return std::nullopt;
    }

    const auto promotion_index = kPromotionSymbols.find(uci[4]);
    if (promotion_index == std::string_view::npos) {
      return std::nullopt;
    }

    // Pawn attacks only cover the diagonals. A quiet promotion goes straight.
    const bool valid_destination =
        target ? (position.attacks_from(*from) & to->mask()) != 0
               : from->file() == to->file();
    if (!valid_destination) {
      return std::nullopt;
    }

    return Move(*from, *to, MoveType::kPromotion,
                static_cast<unsigned>(promotion_index));
  }

  if (uci.size() != 4) {
    return std::nullopt;
  }

  if (piece->type == PieceType::king &&
      (is_white ? (uci == "e1g1" || uci == "e1c1")
                : (uci == "e8g8" || uci == "e8c8"))) {
    return Move(*from, *to, MoveType::kCastling);
  }

  if (piece->type == PieceType::pawn && !target && from->file() != to->file()) {
    if (!(position.EnPassantTarget() & to->mask() &
          position.attacks_from(*from))) {
      return std::nullopt;
    }
    return Move(*from, *to, MoveType::kEnPassant);
  }

  return Move(*from, *to, MoveType::kNormal);
}

std::string Move::ToUci() const {
  std::string uci = from().to_algebraic() + to().to_algebraic();
  if (type() == MoveType::kPromotion) {
    uci += kPromotionSymbols[PromotionIndex()];
  }
  return uci;
}

}  // namespace stonewall
