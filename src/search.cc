#include "search.h"

#include <cmath>
#include <vector>

#include "move_generation.h"
#include "move_play.h"

namespace stonewall {
namespace {

// Keep the first opponent simple. Give the minor pieces a reason to develop
// even when neither side can win material in the next two plies.
int Evaluate(const Position& position) {
  constexpr int kValue[] = {100, 320, 330, 500, 900, 0};
  int score = 0;
  for (const Colour colour : {Colour::white, Colour::black}) {
    for (const PieceType type : {PieceType::pawn, PieceType::knight,
                                 PieceType::bishop, PieceType::rook,
                                 PieceType::queen}) {
      Bitboard pieces = position.pieces(colour, type);
      while (pieces) {
        const Square square = PopFirstSquare(pieces);
        int value = kValue[static_cast<unsigned>(type)];
        const int centre = 14 - std::abs(2 * square.rank() - 9) -
                           std::abs(2 * (square.file() - 'a') - 7);
        if (type == PieceType::knight || type == PieceType::bishop) {
          value += 3 * centre;
        } else if (type == PieceType::pawn) {
          value += centre;
        }
        score += colour == position.side_to_move ? value : -value;
      }
    }
  }
  return score;
}

}  // namespace

bool InCheck(const Position& position) {
  const Colour mover = position.side_to_move;
  const auto king = position.king_square(mover);
  return king && position.IsSquareAttacked(*king, Opposite(mover));
}

Analysis Search(Position& position, unsigned depth) {
  std::vector<Move> moves;
  GenerateLegalMoves(position, moves);
  if (moves.empty()) {
    return {InCheck(position) ? -30000 : 0, std::nullopt};
  }
  if (depth == 0) {
    return {Evaluate(position), {}};
  }

  Analysis best{-32000, {}};
  for (const Move move : moves) {
    const auto undo = MakeMove(position, move).value();
    const int score = -Search(position, depth - 1).score;
    UnmakeMove(position, undo);
    if (score > best.score) {
      best = {score, move};
    }
  }
  return best;
}

}  // namespace stonewall
