#include "evaluation/evaluation.hpp"

#include <iostream>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"

namespace {

using stonewall::Evaluate;
using stonewall::Opposite;
using stonewall::Position;

bool ExpectScore(std::string_view scenario, Position position, int expected) {
  const int score = Evaluate(position);
  position.side_to_move = Opposite(position.side_to_move);
  const int opponent_score = Evaluate(position);
  if (score != expected || opponent_score != -expected) {
    std::cerr << scenario << " expected " << expected << " and " << -expected
              << ", got " << score << " and " << opponent_score << '\n';
    return false;
  }
  return true;
}

}  // namespace

int main() {
  // Only the knight changes its square. Moving from g1 to f3 gains 36.
  const auto knight_developed =
      Position::FromFen(
          "rnbqkbnr/pppppppp/8/8/8/5N2/PPPPPPPP/RNBQKB1R b KQkq - 1 1")
          .value();
  // The kings cancel. The pawn on c6 scores 94 for material and 85 for c6.
  const auto passed_pawn =
      Position::FromFen("4k3/8/2P5/8/8/8/8/4K3 w - - 0 30").value();

  // Phase 8 blends -508 and -300. Round towards zero after combining them.
  const auto mixed_material =
      Position::FromFen("3q2k1/8/2b5/8/3N4/6P1/8/R3K3 w - - 0 30").value();
  const auto colours_reversed =
      Position::FromFen("r3k3/8/6p1/3n4/8/2B5/8/3Q2K1 b - - 0 30").value();

  // The extra queen takes the phase to 28. Use the full middlegame score.
  const auto promoted_queen =
      Position::FromFen(
          "rnbqkbnr/pp1ppppp/8/8/2Q5/8/PP1PPPPP/RNBQKBNR w - - 0 14")
          .value();

  if (!ExpectScore("starting position", Position{}, 0) ||
      !ExpectScore("knight developed", knight_developed, -36) ||
      !ExpectScore("passed pawn", passed_pawn, 179) ||
      !ExpectScore("mixed material", mixed_material, -369) ||
      !ExpectScore("colours reversed and ranks mirrored", colours_reversed,
                   -369) ||
      !ExpectScore("promoted queen", promoted_queen, 1016)) {
    return 1;
  }
}
