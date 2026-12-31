#include "search/move_ordering.hpp"

#include <algorithm>
#include <functional>
#include <optional>
#include <span>
#include <tuple>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"

namespace stonewall {

void OrderMoves(const Position& position, std::span<Move> legal_moves) {
  const auto priority = [&position](Move move) {
    std::optional<PieceType> victim;
    if (move.type() == MoveType::kEnPassant) {
      victim = PieceType::kPawn;
    } else if (const auto captured = position.piece_on(move.to())) {
      victim = captured->type;
    }
    // PieceType runs from pawn to king. For the same victim, try the
    // cheapest attacker first (MVV-LVA).
    const auto attacker = position.piece_on(move.from())->type;
    return std::tuple{move.promotion(), victim, -static_cast<int>(attacker)};
  };

  // Most moves are quiet. Only sort the captures and promotions up front.
  auto first_quiet = legal_moves.begin();
  for (auto current = legal_moves.begin(); current != legal_moves.end();
       ++current) {
    if (current->type() != MoveType::kPromotion &&
        current->type() != MoveType::kEnPassant &&
        !(position.occupancy() & current->to().mask())) {
      continue;
    }
    const auto insert_at = std::ranges::upper_bound(
        legal_moves.begin(), first_quiet, priority(*current),
        std::ranges::greater{}, priority);
    std::rotate(insert_at, current, current + 1);
    ++first_quiet;
  }
}

}  // namespace stonewall
