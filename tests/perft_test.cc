#include "move_generation.h"
#include "move_play.h"

#include <cstdint>
#include <iostream>
#include <vector>

namespace {

using stonewall::Move;
using stonewall::Position;

bool CountLeaves(Position& position, int depth, std::uint64_t& leaves) {
  if (depth == 0) {
    ++leaves;
    return true;
  }

  const Position before = position;
  std::vector<Move> moves;
  GenerateLegalMoves(position, moves);
  for (const Move move : moves) {
    const auto undo = MakeMove(position, move);
    if (!undo) {
      std::cerr << "Rejected generated move " << move.ToUci() << '\n';
      return false;
    }
    const bool counted = CountLeaves(position, depth - 1, leaves);
    UnmakeMove(position, *undo);
    if (!counted) {
      return false;
    }
    if (position != before) {
      std::cerr << "Failed to undo " << move.ToUci() << '\n';
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  Position start;
  constexpr std::uint64_t expected[] = {1, 20, 400, 8902, 197281};
  for (int depth = 1; depth <= 4; ++depth) {
    std::uint64_t leaves = 0;
    if (!CountLeaves(start, depth, leaves)) {
      return 1;
    }
    if (leaves != expected[depth]) {
      std::cerr << "At depth " << depth << " expected " << expected[depth]
                << " positions, got " << leaves << '\n';
      return 1;
    }
  }
}
