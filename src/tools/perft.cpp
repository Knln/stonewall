#include "tools/perft.hpp"

#include <cstdint>
#include <expected>
#include <limits>
#include <string>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"

namespace stonewall {
namespace {

// Only the root needs a breakdown by move. Below it we just add the counts.
std::expected<std::uint64_t, std::string> CountLeaves(
    Position& position, unsigned plies_left,
    std::vector<PerftBranch>* root_branches = nullptr) {
  if (plies_left == 0) {
    return 1;
  }

  const Position before_move = position;
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  std::uint64_t total_nodes = 0;
  for (const Move move : legal_moves) {
    // Play the last ply too. Just counting the moves would miss a broken
    // make or undo at the end of each line.
    const auto undo = MakeMove(position, move);
    if (!undo) {
      return std::unexpected("Rejected generated move " + move.ToUci());
    }
    const auto branch_nodes = CountLeaves(position, plies_left - 1);
    UnmakeMove(position, *undo);
    if (!branch_nodes) {
      return branch_nodes;
    }
    if (position != before_move) {
      return std::unexpected("Failed to undo " + move.ToUci());
    }
    if (*branch_nodes >
        std::numeric_limits<std::uint64_t>::max() - total_nodes) {
      return std::unexpected("Perft count exceeds 64 bits");
    }
    total_nodes += *branch_nodes;
    if (root_branches != nullptr) {
      root_branches->push_back({move, *branch_nodes});
    }
  }
  return total_nodes;
}

}  // namespace

std::expected<PerftResult, std::string> Perft(Position position,
                                              unsigned depth) {
  PerftResult result;
  const auto total_nodes = CountLeaves(position, depth, &result.branches);
  if (!total_nodes) {
    return std::unexpected(total_nodes.error());
  }
  result.total_nodes = *total_nodes;
  return result;
}

}  // namespace stonewall
