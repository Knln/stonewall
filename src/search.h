#ifndef STONEWALL_SRC_SEARCH_H_
#define STONEWALL_SRC_SEARCH_H_

#include <optional>

#include "chess_move.h"
#include "chess_position.hpp"

namespace stonewall {

struct Analysis {
  // Centipawns for the side to move. A terminal position has no reply.
  int score;
  std::optional<Move> best_move;
};

[[nodiscard]] bool InCheck(const Position& position);

// Search a playable position. Restore it before returning to the caller.
[[nodiscard]] Analysis Search(Position& position, unsigned depth);

}  // namespace stonewall

#endif  // STONEWALL_SRC_SEARCH_H_
