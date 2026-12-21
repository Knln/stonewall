#include "move_generation.h"
#include "move_play.h"

#include <algorithm>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

using stonewall::GenerateLegalMoves;
using stonewall::IsLegal;
using stonewall::MakeMove;
using stonewall::Move;
using stonewall::Position;
using stonewall::UnmakeMove;

Position Board(std::string_view fen) {
  return Position::decode_fen(fen).value();
}

bool ExpectLegality(Position position, Move move, bool expected) {
  const Position before = position;
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const auto occurrences =
      std::count(legal_moves.begin(), legal_moves.end(), move);
  if (occurrences != (expected ? 1 : 0) ||
      IsLegal(position, move) != expected || position != before) {
    std::cerr << "Wrong legality for " << move.ToUci() << '\n';
    return false;
  }

  const auto undo = MakeMove(position, move);
  if (undo.has_value() != expected) {
    std::cerr << "Wrong make result for " << move.ToUci() << '\n';
    return false;
  }
  if (undo) {
    UnmakeMove(position, *undo);
  }
  if (position != before) {
    std::cerr << "Position changed after " << move.ToUci() << '\n';
    return false;
  }
  return true;
}

bool ExpectLegality(const Position& position, std::string_view uci,
                    bool expected) {
  const auto move = Move::FromUci(uci, position).value();
  return ExpectLegality(position, move, expected);
}

}  // namespace

int main() {
  const Position start{};
  if (!ExpectLegality(start, "e2e5", false) ||
      !ExpectLegality(start, "a1a3", false) ||
      !ExpectLegality(start, "b1b3", false)) {
    return 1;
  }

  const auto missing_king = Board("8/8/8/8/8/8/4P3/4K3 w - - 0 1");
  const auto extra_king = Board("4k3/8/8/8/8/8/4P3/3KK3 w - - 0 1");
  if (!ExpectLegality(missing_king, "e2e4", false) ||
      !ExpectLegality(extra_king, "e2e4", false)) {
    return 1;
  }

  const auto pin = Board("k3r3/8/8/8/8/8/4R3/4K3 w - - 8 12");
  if (!ExpectLegality(pin, "e2d2", false) ||
      !ExpectLegality(pin, "e2e8", true)) {
    return 1;
  }

  // Blocking the rook still leaves the bishop on b4 giving check.
  const auto double_check = Board("4r2k/8/8/8/1b6/8/R7/4K3 w - - 0 1");
  if (!ExpectLegality(double_check, "a2e2", false) ||
      !ExpectLegality(double_check, "e1f1", true)) {
    return 1;
  }

  // Taking on g6 clears both f5 and g5. The rook on h5 then sees our king.
  const auto discovery = Board("k7/8/8/4KPpr/8/8/8/8 w - g6 0 2");
  const auto evasion = Board("k7/8/8/3pP3/4K3/8/8/8 w - d6 0 2");
  if (!ExpectLegality(discovery, "f5g6", false) ||
      !ExpectLegality(evasion, "e5d6", true)) {
    return 1;
  }

  // A move saved from another position can have the right squares but
  // take the wrong pawn.
  const auto capture = Board("k7/8/3p4/4P3/4K3/8/8/8 w - - 0 2");
  const auto stale_capture = Move::FromUci("e5d6", capture).value();
  const auto stale_en_passant = Move::FromUci("e5d6", evasion).value();
  if (!ExpectLegality(evasion, stale_capture, false) ||
      !ExpectLegality(capture, stale_en_passant, false)) {
    return 1;
  }

  const auto in_check = Board("k3r3/8/8/8/8/8/8/4K2R w K - 0 1");
  const auto through_check = Board("k4r2/8/8/8/8/8/8/4K2R w K - 0 1");
  const auto into_check = Board("k5r1/8/8/8/8/8/8/4K2R w K - 0 1");
  const auto no_rights = Board("k7/8/8/8/8/8/8/4K2R w - - 0 1");
  // Black can castle even though the rook crosses an attacked b8.
  const auto attacked_b8 = Board("r3k3/8/8/8/8/8/8/1R5K b q - 0 1");
  if (!ExpectLegality(in_check, "e1g1", false) ||
      !ExpectLegality(through_check, "e1g1", false) ||
      !ExpectLegality(into_check, "e1g1", false) ||
      !ExpectLegality(no_rights, "e1g1", false) ||
      !ExpectLegality(attacked_b8, "e8c8", true)) {
    return 1;
  }

  const auto checkmate = Board("7k/6Q1/5K2/8/8/8/8/8 b - - 0 1");
  const auto stalemate = Board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
  for (const auto& position : {checkmate, stalemate}) {
    std::vector<Move> moves{Move::FromUci("e2e4", start).value()};
    GenerateLegalMoves(position, moves);
    if (!moves.empty()) {
      std::cerr << "Unexpected escape " << moves.front().ToUci() << '\n';
      return 1;
    }
  }
}
