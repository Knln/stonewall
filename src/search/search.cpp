#include "search/search.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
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

// Start a new one for each depth so its first node checks the clock.
struct SearchTimer {
  std::optional<std::chrono::steady_clock::time_point> deadline;
  std::uint64_t nodes = 0;
  bool expired = false;
};

// Once the timer expires, ignore the result. The search was cut short.
Analysis Negamax(Position& position, GameHistory& history, unsigned depth,
                 unsigned ply, int alpha, int beta, SearchTimer& timer,
                 std::optional<Move> first_move = std::nullopt) {
  // Most nodes are leaves, so count them too or the checks drift apart.
  constexpr unsigned kNodesPerClockCheck = 1024;
  if (timer.nodes++ % kNodesPerClockCheck == 0 && timer.deadline) {
    timer.expired = std::chrono::steady_clock::now() >= *timer.deadline;
    if (timer.expired) {
      return {};
    }
  }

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
  if (first_move) {
    const auto found = std::ranges::find(legal_moves, *first_move);
    std::rotate(legal_moves.begin(), found, found + 1);
  }
  for (const Move move : legal_moves) {
    const auto undo = MakeMove(position, move).value();
    history.Push(position);
    // A lower bound for us is an upper bound for our opponent.
    const int score =
        -Negamax(position, history, depth - 1, ply + 1, -beta, -alpha, timer)
             .score;
    history.Pop();
    UnmakeMove(position, undo);
    if (timer.expired) {
      return result;
    }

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

Analysis Search(Position position, GameHistory history, unsigned depth,
                std::optional<std::chrono::steady_clock::time_point> deadline) {
  // Leave the deadline out here so we always have a result to return.
  SearchTimer no_deadline;
  Analysis result = Negamax(position, history, std::min(depth, 1u), 0,
                            -kInfiniteScore, kInfiniteScore, no_deadline);
  result.depth = std::min(depth, 1u);
  std::uint64_t nodes = no_deadline.nodes;
  // The last depth's best move is a good first guess and usually prunes more.
  // Keep going without one. A deeper search can still beat a draw claim.
  for (unsigned completed = 1;
       completed < depth && result.outcome == GameOutcome::kOngoing;
       ++completed) {
    SearchTimer timer{deadline};
    Analysis deeper =
        Negamax(position, history, completed + 1, 0, -kInfiniteScore,
                kInfiniteScore, timer, result.best_move);
    nodes += timer.nodes;
    if (timer.expired) {
      break;
    }
    deeper.depth = completed + 1;
    result = deeper;
  }
  result.nodes = nodes;
  // The board only needs to know which side mates.
  result.score = std::clamp(result.score, -kBoardMateScore, kBoardMateScore);
  return result;
}

}  // namespace stonewall
