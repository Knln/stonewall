#ifndef STONEWALL_SRC_MOVE_GENERATION_H_
#define STONEWALL_SRC_MOVE_GENERATION_H_

#include <vector>

#include "chess_move.h"
#include "chess_position.hpp"

namespace stonewall {

// Replaces the previous moves but keeps the caller's storage. We check the
// pieces and the path here. King safety, including castling, is separate.
void GeneratePseudoLegalMoves(const Position& position,
                              std::vector<Move>& moves);

}  // namespace stonewall

#endif  // STONEWALL_SRC_MOVE_GENERATION_H_
