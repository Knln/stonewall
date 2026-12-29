#ifndef STONEWALL_SRC_SEARCH_SEARCH_HPP_
#define STONEWALL_SRC_SEARCH_SEARCH_HPP_

#include <optional>

#include "position/chess_move.hpp"
#include "rules/game_history.hpp"

namespace stonewall {

struct Position;

struct Analysis {
  // Centipawns for the side to move.
  int score;
  // A search at positive depth can return no move if the game ends or we claim.
  std::optional<Move> best_move;
  GameOutcome outcome;
  // A claim can be available even when we find a better move.
  std::optional<DrawClaim> draw_claim;
};

// The history must include this position. Search restores both before returning.
[[nodiscard]] Analysis Search(Position& position, GameHistory& history,
                              unsigned depth);

}  // namespace stonewall

#endif  // STONEWALL_SRC_SEARCH_SEARCH_HPP_
