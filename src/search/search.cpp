#include "search/search.hpp"

#include <algorithm>
#include <optional>
#include <vector>

#include "evaluation/evaluation.hpp"
#include "position/chess_move.hpp"
#include "position/chess_position.hpp"
#include "rules/game_history.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"
#include "search/move_ordering.hpp"

namespace stonewall {
namespace {

constexpr int kBoardMateScore = 30000;
constexpr int kInfiniteScore = 32000;
constexpr int kMateScore = kInfiniteScore - 1;

int MatedIn(unsigned ply) {
  // Mate on ply 3 beats mate on ply 5. If we're losing, hold out longer.
  constexpr unsigned kMaxMatePly = kMateScore - kBoardMateScore;
  return -kMateScore + static_cast<int>(std::min(ply, kMaxMatePly));
}

Analysis Negamax(Position& position, GameHistory& history, unsigned depth,
                 unsigned ply, int alpha, int beta) {
  if (depth == 0 && history.CanConfirmPlayWithoutClaim(position)) {
    return {Evaluate(position), std::nullopt, GameOutcome::kOngoing,
            std::nullopt};
  }

  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const GameOutcome outcome = history.Outcome(position, legal_moves);
  if (outcome != GameOutcome::kOngoing) {
    const int score = outcome == GameOutcome::kCheckmate ? MatedIn(ply) : 0;
    return {score, std::nullopt, outcome, std::nullopt};
  }

  const auto draw_claim = history.Claim(position, legal_moves);
  if (depth == 0) {
    const int score = Evaluate(position);
    return {draw_claim ? std::max(score, 0) : score, std::nullopt, outcome,
            draw_claim};
  }

  // A draw claim is worth zero. Only play on if we can do better.
  Analysis result{draw_claim ? 0 : -kInfiniteScore, std::nullopt, outcome,
                  draw_claim};
  alpha = std::max(alpha, result.score);
  if (alpha >= beta) {
    return result;
  }

  OrderMoves(position, legal_moves);
  for (const Move move : legal_moves) {
    const auto undo = MakeMove(position, move).value();
    history.Push(position);
    // A lower bound for us is an upper bound for our opponent.
    const int score =
        -Negamax(position, history, depth - 1, ply + 1, -beta, -alpha).score;
    history.Pop();
    UnmakeMove(position, undo);

    if (score > result.score) {
      result.score = score;
      result.best_move = move;
    }
    alpha = std::max(alpha, score);
    if (alpha >= beta) {
      // Our opponent already has a better reply or one just as good.
      break;
    }
  }
  return result;
}

}  // namespace

Analysis Search(Position position, GameHistory history, unsigned depth) {
  Analysis result =
      Negamax(position, history, depth, 0, -kInfiniteScore, kInfiniteScore);
  // The board only needs to know which side mates.
  result.score = std::clamp(result.score, -kBoardMateScore, kBoardMateScore);
  return result;
}

}  // namespace stonewall
