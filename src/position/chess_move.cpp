#include "position/chess_move.hpp"

#include <optional>
#include <string>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"

namespace stonewall {
namespace {

constexpr std::string_view kPromotionSymbols = "nbrq";

}  // namespace

std::optional<Move> Move::FromUci(std::string_view uci,
                                  const Position& position) {
  // Only promotions have a fifth character, as in a7a8n.
  if (uci.size() != 4 && uci.size() != 5) {
    return std::nullopt;
  }

  const auto from = Square::FromAlgebraic(uci.substr(0, 2));
  const auto to = Square::FromAlgebraic(uci.substr(2, 2));
  if (!from || !to || from == to) {
    return std::nullopt;
  }

  const auto piece = position.piece_on(*from);
  if (!piece || piece->colour != position.side_to_move) {
    return std::nullopt;
  }

  const auto destination_piece = position.piece_on(*to);
  if (destination_piece &&
      (destination_piece->colour == piece->colour ||
       destination_piece->type == PieceType::kKing)) {
    return std::nullopt;
  }

  const bool is_white = piece->colour == Colour::kWhite;
  if (piece->type == PieceType::kPawn &&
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
        destination_piece ? (position.AttacksFrom(*from) & to->mask()) != 0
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

  if (piece->type == PieceType::kKing &&
      *from == HomeSquare(piece->colour, 'e') &&
      (*to == HomeSquare(piece->colour, 'g') ||
       *to == HomeSquare(piece->colour, 'c'))) {
    return Move(*from, *to, MoveType::kCastling);
  }

  if (piece->type == PieceType::kPawn && !destination_piece &&
      from->file() != to->file()) {
    if (!(position.EnPassantTarget() & to->mask() &
          position.AttacksFrom(*from))) {
      return std::nullopt;
    }
    return Move(*from, *to, MoveType::kEnPassant);
  }

  return Move(*from, *to, MoveType::kNormal);
}

std::string Move::ToUci() const {
  std::string uci = from().ToAlgebraic() + to().ToAlgebraic();
  if (type() == MoveType::kPromotion) {
    uci += kPromotionSymbols[PromotionIndex()];
  }
  return uci;
}

}  // namespace stonewall
