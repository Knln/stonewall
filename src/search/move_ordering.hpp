#ifndef STONEWALL_SRC_SEARCH_MOVE_ORDERING_HPP_
#define STONEWALL_SRC_SEARCH_MOVE_ORDERING_HPP_

#include <span>

#include "position/chess_move.hpp"

namespace stonewall {

struct Position;

// Try promotions and captures first. Keep the original order for ties.
void OrderMoves(const Position& position, std::span<Move> legal_moves);

}  // namespace stonewall

#endif  // STONEWALL_SRC_SEARCH_MOVE_ORDERING_HPP_
