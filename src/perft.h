#ifndef STONEWALL_SRC_PERFT_H_
#define STONEWALL_SRC_PERFT_H_

#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "chess_move.h"
#include "chess_position.hpp"

namespace stonewall {

struct PerftBranch {
  Move move;
  std::uint64_t nodes;
};

struct PerftResult {
  std::uint64_t total_nodes = 0;
  std::vector<PerftBranch> branches;
};

// Count legal sequences of exactly depth plies, grouped by first move.
// At depth zero the position itself counts once, even in checkmate.
[[nodiscard]] std::expected<PerftResult, std::string> Perft(Position position,
                                                            unsigned depth);

}  // namespace stonewall

#endif  // STONEWALL_SRC_PERFT_H_
