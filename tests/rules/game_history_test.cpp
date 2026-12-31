#include "rules/game_history.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <string_view>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"

namespace {

using stonewall::GameHistory;
using stonewall::GameOutcome;
using stonewall::GenerateLegalMoves;
using stonewall::MakeMove;
using stonewall::Move;
using stonewall::Position;
using stonewall::UndoState;
using stonewall::UnmakeMove;

UndoState Play(Position& position, GameHistory& history, std::string_view uci) {
  const auto undo = MakeMove(position, Move::FromUci(uci, position).value());
  history.Push(position);
  return undo.value();
}

bool ExpectOutcome(std::string_view scenario, const Position& position,
                   const GameHistory& history, GameOutcome expected) {
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  if (history.Outcome(position, legal_moves) != expected) {
    std::cerr << scenario << ": wrong outcome\n";
    return false;
  }
  return true;
}

bool ExpectClaim(std::string_view scenario, Position& position,
                 const GameHistory& history, GameOutcome reason,
                 bool requires_move, std::string_view expected_move = {}) {
  const auto before = position;
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const auto claim = history.Claim(position, legal_moves);
  if (!claim || claim->reason != reason ||
      claim->intended_move.has_value() != requires_move || position != before) {
    std::cerr << scenario << ": wrong claim or position changed\n";
    return false;
  }
  if (claim->intended_move &&
      (std::find(legal_moves.begin(), legal_moves.end(),
                 *claim->intended_move) == legal_moves.end() ||
       (!expected_move.empty() &&
        claim->intended_move->ToUci() != expected_move))) {
    std::cerr << scenario << ": wrong announced move\n";
    return false;
  }
  return true;
}

bool RepetitionAndUndo() {
  Position position;
  GameHistory history(position);
  constexpr std::array<std::string_view, 4> kCycle{"g1f3", "g8f6", "f3g1",
                                                   "f6g8"};
  std::vector<UndoState> undos;
  for (unsigned ply = 0; ply < 16; ++ply) {
    undos.push_back(Play(position, history, kCycle[ply % kCycle.size()]));
    if (ply == 6 &&
        !ExpectClaim("announced third occurrence", position, history,
                     GameOutcome::kThreefoldRepetition, true, "f6g8")) {
      return false;
    }
    if (ply == 7 && !ExpectClaim("third occurrence", position, history,
                                 GameOutcome::kThreefoldRepetition, false)) {
      return false;
    }
    const auto expected =
        ply == 15 ? GameOutcome::kFivefoldRepetition : GameOutcome::kOngoing;
    if (!ExpectOutcome("knight cycle", position, history, expected)) {
      return false;
    }
  }

  while (!undos.empty()) {
    history.Pop();
    UnmakeMove(position, undos.back());
    undos.pop_back();
    if (!ExpectOutcome("repetition after undo", position, history,
                       GameOutcome::kOngoing)) {
      return false;
    }
  }
  return position == Position{};
}

bool RepetitionIdentity(std::string_view scenario, std::string_view fen,
                        std::array<std::string_view, 4> cycle,
                        GameOutcome expected) {
  auto position = Position::FromFen(fen).value();
  GameHistory history(position);
  for (int repeat = 0; repeat < 4; ++repeat) {
    for (const auto move : cycle) {
      Play(position, history, move);
    }
  }
  return ExpectOutcome(scenario, position, history, expected);
}

bool MoveCount() {
  auto position = Position::FromFen("7k/5Q2/6K1/8/8/8/8/8 w - - 99 50").value();
  GameHistory history(position);
  if (!ExpectClaim("announced 50-move draw", position, history,
                   GameOutcome::kFiftyMove, true)) {
    return false;
  }
  Play(position, history, "f7f6");
  if (!ExpectClaim("50-move draw", position, history, GameOutcome::kFiftyMove,
                   false) ||
      !ExpectOutcome("50 moves requires a claim", position, history,
                     GameOutcome::kOngoing)) {
    return false;
  }

  position = Position::FromFen("7k/5Q2/6K1/8/8/8/8/8 w - - 149 75").value();
  history = GameHistory(position);
  Play(position, history, "f7g7");
  if (!ExpectOutcome("mate on move 75", position, history,
                     GameOutcome::kCheckmate)) {
    return false;
  }
  position = Position::FromFen("7k/5Q2/6K1/8/8/8/8/8 w - - 149 75").value();
  history = GameHistory(position);
  Play(position, history, "f7f6");
  return ExpectOutcome("automatic 75-move draw", position, history,
                       GameOutcome::kSeventyFiveMove);
}

}  // namespace

int main() {
  const auto bare_kings =
      Position::FromFen("7k/8/8/8/8/8/8/K7 w - - 0 1").value();
  const auto two_knights =
      Position::FromFen("7k/8/8/8/8/8/8/KNN5 w - - 0 1").value();
  const auto forced_capture =
      Position::FromFen("8/8/8/8/8/1k6/8/Kr6 w - - 0 1").value();
  const auto must_take_either_knight =
      Position::FromFen("8/8/8/8/8/2k5/n7/Kn6 w - - 0 1").value();
  const auto locked_pawns =
      Position::FromFen("k7/8/8/p1p1p1p1/P1P1P1P1/8/8/K7 w - a6 0 30").value();
  const auto forced_capture_locked_pawns =
      Position::FromFen("k7/8/8/8/8/p1p1p1p1/P1P1P1P1/Kr6 w - - 1 61").value();
  const auto forced_capture_open_file =
      Position::FromFen("k7/8/8/8/8/p1p1p3/P1P1P3/Kr6 w - - 1 61").value();
  const auto king_can_cross =
      Position::FromFen("k7/8/8/p1p1p3/P1P1P3/8/8/K7 w - - 0 1").value();
  constexpr std::array<std::string_view, 4> kKingCycle{"e1f1", "a8b8", "f1e1",
                                                       "b8a8"};
  if (!RepetitionAndUndo() || !MoveCount() ||
      !RepetitionIdentity("legal en passant changes the position",
                          "k7/8/8/3pP3/8/8/8/4K3 w - d6 0 2", kKingCycle,
                          GameOutcome::kOngoing) ||
      !RepetitionIdentity("pinned en passant leaves the same position",
                          "k3r3/8/8/3pP3/8/8/8/4K3 w - d6 0 2", kKingCycle,
                          GameOutcome::kFivefoldRepetition) ||
      !RepetitionIdentity("losing castling rights changes the position",
                          "k7/8/8/8/8/8/8/4K2R w K - 0 1",
                          {"h1h2", "a8b8", "h2h1", "b8a8"},
                          GameOutcome::kOngoing) ||
      !ExpectOutcome("bare kings", bare_kings, GameHistory(bare_kings),
                     GameOutcome::kDeadPosition) ||
      !ExpectOutcome("only reply leaves bare kings", forced_capture,
                     GameHistory(forced_capture), GameOutcome::kDeadPosition) ||
      !ExpectOutcome(
          "either capture leaves one knight", must_take_either_knight,
          GameHistory(must_take_either_knight), GameOutcome::kDeadPosition) ||
      !ExpectOutcome("neither king can cross", locked_pawns,
                     GameHistory(locked_pawns), GameOutcome::kDeadPosition) ||
      !ExpectOutcome("Kxb1 leaves locked pawns", forced_capture_locked_pawns,
                     GameHistory(forced_capture_locked_pawns),
                     GameOutcome::kDeadPosition) ||
      !ExpectOutcome("Kxb1 leaves a way round", forced_capture_open_file,
                     GameHistory(forced_capture_open_file),
                     GameOutcome::kOngoing) ||
      !ExpectOutcome("king can walk round the pawns", king_can_cross,
                     GameHistory(king_can_cross), GameOutcome::kOngoing) ||
      !ExpectOutcome("two knights can mate with help", two_knights,
                     GameHistory(two_knights), GameOutcome::kOngoing)) {
    return 1;
  }
}
