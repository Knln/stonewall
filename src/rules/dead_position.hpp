#ifndef STONEWALL_SRC_RULES_DEAD_POSITION_HPP_
#define STONEWALL_SRC_RULES_DEAD_POSITION_HPP_

#include <span>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"

namespace stonewall {

// Only return true when we can rule out mate for both sides.
[[nodiscard]] bool IsDeadPosition(const Position& position,
                                  std::span<const Move> legal_moves);

}  // namespace stonewall

#endif  // STONEWALL_SRC_RULES_DEAD_POSITION_HPP_
