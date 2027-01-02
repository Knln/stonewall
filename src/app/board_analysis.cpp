#include <chrono>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"
#include "rules/game_history.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"
#include "search/search.hpp"

namespace stonewall {
namespace {

std::string_view OutcomeName(GameOutcome outcome) {
  switch (outcome) {
    case GameOutcome::kOngoing:
      return "ongoing";
    case GameOutcome::kCheckmate:
      return "checkmate";
    case GameOutcome::kStalemate:
      return "stalemate";
    case GameOutcome::kDeadPosition:
      return "dead-position";
    case GameOutcome::kFivefoldRepetition:
      return "fivefold-repetition";
    case GameOutcome::kSeventyFiveMove:
      return "seventy-five-move";
    case GameOutcome::kThreefoldRepetition:
      return "threefold-repetition";
    case GameOutcome::kFiftyMove:
      return "fifty-move";
  }
  std::unreachable();
}

int PrintAnalysis(Position& position, GameHistory& history, bool claim_draw) {
  constexpr unsigned kSearchDepth = 6;
  // The web server kills us after 15 seconds. Answer well before that.
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds{10};
  // A claim depends on the moves already played and the legal replies.
  Analysis result =
      Search(position, history, claim_draw ? 0 : kSearchDepth, deadline);
  if (claim_draw) {
    if (!result.draw_claim) {
      return 1;
    }
    result = {0, std::nullopt, result.draw_claim->reason, std::nullopt};
  }
  const std::string best_move =
      result.best_move ? result.best_move->ToUci() : "";

  // A positive score on the board always favours White.
  const int white_score =
      position.side_to_move == Colour::kWhite ? result.score : -result.score;
  std::cout << R"({"board":")";
  for (int square_index = 0; square_index < 64; ++square_index) {
    const auto square = Square::FromBitIndex(square_index).value();
    const auto piece = position.piece_on(square);
    std::cout << (piece ? piece->fen_symbol() : '.');
  }
  std::cout << R"(","score":)" << white_score << R"(,"best":")" << best_move
            << R"(","check":)" << (InCheck(position) ? "true" : "false")
            << R"(,"outcome":")" << OutcomeName(result.outcome)
            << R"(","bestClaimsDraw":)"
            << (result.draw_claim && !result.best_move ? "true" : "false")
            << R"(,"drawClaim":)";
  if (result.draw_claim) {
    std::cout << R"({"reason":")" << OutcomeName(result.draw_claim->reason)
              << R"(","move":)";
    if (result.draw_claim->intended_move) {
      std::cout << '"' << result.draw_claim->intended_move->ToUci() << '"';
    } else {
      std::cout << "null";
    }
    std::cout << '}';
  } else {
    std::cout << "null";
  }
  std::cout << R"(,"moves":[)";
  std::vector<Move> legal_moves;
  if (result.outcome == GameOutcome::kOngoing) {
    GenerateLegalMoves(position, legal_moves);
  }
  const char* separator = "";
  for (const Move move : legal_moves) {
    std::cout << separator << '"' << move.ToUci() << '"';
    separator = ",";
  }
  std::cout << "]}\n";
  return 0;
}

}  // namespace
}  // namespace stonewall

int main(int argc, char* argv[]) {
  const bool claim_draw =
      argc > 1 && std::string_view{argv[argc - 1]} == "--claim-draw";
  stonewall::Position position;
  stonewall::GameHistory history{position};
  std::vector<stonewall::Move> legal_moves;
  const int move_end = claim_draw ? argc - 1 : argc;
  for (int argument_index = 1; argument_index < move_end; ++argument_index) {
    stonewall::GenerateLegalMoves(position, legal_moves);
    if (history.Outcome(position, legal_moves) !=
        stonewall::GameOutcome::kOngoing) {
      return 1;
    }
    const auto move = stonewall::Move::FromUci(argv[argument_index], position);
    if (!move || !stonewall::MakeMove(position, *move)) {
      return 1;
    }
    history.Push(position);
  }
  return stonewall::PrintAnalysis(position, history, claim_draw);
}
