#ifndef STONEWALL_SRC_SEARCH_SEARCH_HPP_
#define STONEWALL_SRC_SEARCH_SEARCH_HPP_

#include <chrono>
#include <cstdint>
#include <optional>

#include "position/chess_move.hpp"
#include "rules/game_history.hpp"

namespace stonewall {

struct Position;

struct Analysis {
  // Positive scores favour the side to move. Mate is +30000 or -30000.
  int score;
  // No move at depth zero, after the game ends or when we take a draw.
  std::optional<Move> best_move;
  GameOutcome outcome;
  // A claim can be available even when we find a better move.
  std::optional<DrawClaim> draw_claim;
  // The last depth we finished, and every position searched on the way.
  unsigned depth = 0;
  std::uint64_t nodes = 0;
};

// History includes the current position. Copy both once so we can search
// the same game on two threads without playing moves on each other's boards.
// At the deadline we keep the last depth we finished. Depth one always runs.
[[nodiscard]] Analysis Search(
    Position position, GameHistory history, unsigned depth,
    std::optional<std::chrono::steady_clock::time_point> deadline =
        std::nullopt);

}  // namespace stonewall

#endif  // STONEWALL_SRC_SEARCH_SEARCH_HPP_
