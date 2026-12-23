#include "search.h"

#include <cstdlib>
#include <vector>

#include "move_generation.h"
#include "move_play.h"

namespace stonewall {
namespace {

constexpr int kMateScore = 30000;
constexpr int kInfiniteScore = 32000;

// The centre sits between four squares. Double the distances so we can
// use integers. A corner scores 0 and each of d4, e4, d5 and e5 scores 12.
int CentreBonus(Square square) {
  const int file_distance = std::abs(2 * (square.file() - 'a') - 7);
  const int rank_distance = std::abs(2 * square.rank() - 9);
  return 14 - file_distance - rank_distance;
}

int Evaluate(const Position& position) {
  constexpr int kPieceValues[] = {100, 320, 330, 500, 900, 0};
  int score = 0;
  for (const Colour colour : {Colour::kWhite, Colour::kBlack}) {
    for (const PieceType type :
         {PieceType::kPawn, PieceType::kKnight, PieceType::kBishop,
          PieceType::kRook, PieceType::kQueen}) {
      Bitboard pieces = position.pieces(colour, type);
      while (pieces) {
        const Square square = PopFirstSquare(pieces);
        int value = kPieceValues[static_cast<unsigned>(type)];
        if (type == PieceType::kKnight || type == PieceType::kBishop) {
          value += 3 * CentreBonus(square);
        } else if (type == PieceType::kPawn) {
          value += CentreBonus(square);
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
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  if (legal_moves.empty()) {
    return {InCheck(position) ? -kMateScore : 0, std::nullopt};
  }
  if (depth == 0) {
    return {Evaluate(position), std::nullopt};
  }

  Analysis best{-kInfiniteScore, std::nullopt};
  for (const Move move : legal_moves) {
    const auto undo = MakeMove(position, move).value();
    // The reply is scored from our opponent's side of the board.
    const int score = -Search(position, depth - 1).score;
    UnmakeMove(position, undo);
    if (score > best.score) {
      best = {score, move};
    }
  }
  return best;
}

}  // namespace stonewall
