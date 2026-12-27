#ifndef STONEWALL_SRC_DEAD_POSITION_HPP_
#define STONEWALL_SRC_DEAD_POSITION_HPP_

#include <span>

#include "chess_move.hpp"
#include "chess_position.hpp"

namespace stonewall {

// Only return true when we can rule out mate for both sides.
[[nodiscard]] bool IsDeadPosition(const Position& position,
                                  std::span<const Move> legal_moves);

}  // namespace stonewall

#endif  // STONEWALL_SRC_DEAD_POSITION_HPP_
