#include "search/search.hpp"

#include <cstdlib>
#include <initializer_list>
#include <optional>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"
#include "rules/game_history.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"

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

Analysis Search(Position& position, GameHistory& history, unsigned depth) {
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const GameOutcome outcome = history.Outcome(position, legal_moves);
  if (outcome != GameOutcome::kOngoing) {
    return {outcome == GameOutcome::kCheckmate ? -kMateScore : 0, std::nullopt,
            outcome, std::nullopt};
  }
  const auto draw_claim = history.Claim(position, legal_moves);
  if (depth == 0) {
    const int score = Evaluate(position);
    return {draw_claim && score < 0 ? 0 : score, std::nullopt, outcome,
            draw_claim};
  }

  Analysis best{draw_claim ? 0 : -kInfiniteScore, std::nullopt, outcome,
                draw_claim};
  for (const Move move : legal_moves) {
    const auto undo = MakeMove(position, move).value();
    history.Push(position);
    // The reply is scored from our opponent's side of the board.
    const int score = -Search(position, history, depth - 1).score;
    history.Pop();
    UnmakeMove(position, undo);
    if (score > best.score) {
      best.score = score;
      best.best_move = move;
    }
  }
  return best;
}

}  // namespace stonewall
