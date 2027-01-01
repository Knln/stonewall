#include "search/search.hpp"

#include <future>
#include <initializer_list>
#include <iostream>
#include <string_view>

#include "evaluation/evaluation.hpp"
#include "position/chess_position.hpp"
#include "rules/game_history.hpp"
#include "rules/move_play.hpp"

namespace {

using stonewall::Analysis;
using stonewall::Evaluate;
using stonewall::GameHistory;
using stonewall::GameOutcome;
using stonewall::MakeMove;
using stonewall::Position;
using stonewall::Search;

bool ExpectDraw(std::string_view fen, GameOutcome expected) {
  const auto position = Position::FromFen(fen).value();
  const GameHistory history(position);
  for (unsigned depth : {0u, 1u}) {
    const Analysis result = Search(position, history, depth);
    if (result.outcome != expected || result.score != 0 || result.best_move ||
        result.draw_claim) {
      std::cerr << "Expected a draw at depth " << depth << " in " << fen
                << '\n';
      return false;
    }
  }
  return true;
}

bool ExpectReplyAfterE4(unsigned depth, std::string_view move,
                        int black_score) {
  const auto after_e4 =
      Position::FromFen(
          "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1")
          .value();
  const Analysis reply = Search(after_e4, GameHistory(after_e4), depth);
  if (reply.score != black_score || !reply.best_move ||
      reply.best_move->ToUci() != move) {
    std::cerr << "Expected " << move << " with a score of " << black_score
              << " for Black at depth " << depth << '\n';
    return false;
  }
  return true;
}

bool MatchesExhaustiveSearch() {
  // The pawn on e3 can take the queen after Qxd2. At three plies the
  // exhaustive search preferred Qc1 and scored it at +441.
  auto position =
      Position::FromFen("7k/8/8/8/8/4p3/3r4/3Q3K w - - 0 51").value();
  const Analysis best = Search(position, GameHistory(position), 3);
  if (best.score != 441 || !best.best_move ||
      best.best_move->ToUci() != "d1c1" || best.draw_claim) {
    std::cerr << "Expected Qc1 with a score of +441\n";
    return false;
  }

  // At 99 halfmoves Black can claim after Qc1. White can claim now by
  // announcing a quiet move, so there's no reason to play on.
  position.halfmove_clock = 99;
  const Analysis draw = Search(position, GameHistory(position), 3);
  if (draw.score != 0 || draw.best_move || !draw.draw_claim ||
      draw.draw_claim->reason != GameOutcome::kFiftyMove ||
      !draw.draw_claim->intended_move) {
    std::cerr << "Expected a draw claim by intended move\n";
    return false;
  }
  return true;
}

}  // namespace

int main() {
  if (!ExpectReplyAfterE4(2, "g8f6", -32) ||
      !ExpectReplyAfterE4(4, "b8c6", -113) ||
      !ExpectReplyAfterE4(5, "b8c6", 87) || !MatchesExhaustiveSearch() ||
      !ExpectDraw("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", GameOutcome::kStalemate) ||
      !ExpectDraw("7k/8/6K1/8/8/8/8/2B5 w - - 0 1",
                  GameOutcome::kDeadPosition) ||
      !ExpectDraw("7k/5Q2/6K1/8/8/8/8/8 w - - 150 76",
                  GameOutcome::kSeventyFiveMove)) {
    return 1;
  }

  // White can claim now or mate on the last ply before the automatic draw.
  const auto winning =
      Position::FromFen("7k/5Q2/6K1/8/8/8/8/8 w - - 149 76").value();
  const GameHistory game(winning);
  const auto search = [&] { return Search(winning, game, 1); };
  auto worker = std::async(std::launch::async, search);
  const Analysis first = search();
  const Analysis second = worker.get();
  for (const Analysis& result : {first, second}) {
    if (!result.best_move || result.score != 30000 || !result.draw_claim ||
        result.draw_claim->reason != GameOutcome::kFiftyMove ||
        result.outcome != GameOutcome::kOngoing) {
      std::cerr << "Expected mate to beat the draw claim\n";
      return 1;
    }
  }

  auto position = Position::FromFen("7k/5Q2/6K1/8/8/8/8/8 w - - 0 1").value();
  const Position before = position;
  GameHistory history(position);
  const Analysis best = Search(position, history, 3);
  if (position != before || !best.best_move || best.score != 30000 ||
      Search(position, history, 0).score != Evaluate(before)) {
    std::cerr << "Expected the original position and a winning mate score\n";
    return 1;
  }

  // Several queen moves mate straight away. Any of them will do.
  if (!MakeMove(position, *best.best_move)) {
    std::cerr << "Search returned an illegal move\n";
    return 1;
  }
  history.Push(position);
  const Analysis mate = Search(position, history, 0);
  if (mate.outcome != GameOutcome::kCheckmate || mate.score != -30000 ||
      mate.best_move || mate.draw_claim) {
    std::cerr << "Expected mate in one\n";
    return 1;
  }

  // Ka8 allows mate in one. Kc8 makes White take another move.
  const auto defending =
      Position::FromFen("1k6/4Q3/K7/8/8/8/8/8 b - - 0 1").value();
  const Analysis defence = Search(defending, GameHistory(defending), 4);
  if (defence.score != -30000 || !defence.best_move ||
      defence.best_move->ToUci() != "b8c8") {
    std::cerr << "Expected Kc8 to delay mate\n";
    return 1;
  }
}
