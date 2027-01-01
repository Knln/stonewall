#include "rules/move_generation.hpp"

#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"
#include "rules/move_play.hpp"

namespace {

using stonewall::GenerateLegalMoves;
using stonewall::HasLegalMove;
using stonewall::IsLegal;
using stonewall::MakeMove;
using stonewall::Move;
using stonewall::Position;
using stonewall::UnmakeMove;

Position Board(std::string_view fen) {
  return Position::FromFen(fen).value();
}

bool ExpectLegalMoves(const Position& position,
                      std::initializer_list<std::string_view> expected_moves) {
  std::vector<Move> moves;
  GenerateLegalMoves(position, moves);
  const bool can_move = expected_moves.size() != 0;
  if (HasLegalMove(position) != can_move) {
    std::cerr << "Expected both checks to agree on whether we can move\n";
    return false;
  }
  std::vector<std::string_view> unmatched(expected_moves);
  // Remove each match so a duplicate fails even if the total is right.
  for (const Move move : moves) {
    const auto uci = move.ToUci();
    const auto match = std::find(unmatched.begin(), unmatched.end(), uci);
    if (match == unmatched.end()) {
      std::cerr << "Unexpected or duplicate legal move " << uci << '\n';
      return false;
    }
    unmatched.erase(match);
  }
  if (!unmatched.empty()) {
    std::cerr << "Missing legal move " << unmatched.front() << '\n';
    return false;
  }
  return true;
}

bool ExpectLegality(Position position, Move move, bool should_be_legal) {
  const Position before = position;
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const auto occurrences =
      std::count(legal_moves.begin(), legal_moves.end(), move);
  if (occurrences != (should_be_legal ? 1 : 0) ||
      IsLegal(position, move) != should_be_legal || position != before) {
    std::cerr << "Wrong legality for " << move.ToUci() << '\n';
    return false;
  }

  const auto undo = MakeMove(position, move);
  if (undo.has_value() != should_be_legal) {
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
                    bool should_be_legal) {
  const auto move = Move::FromUci(uci, position).value();
  return ExpectLegality(position, move, should_be_legal);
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

  const auto pinned_rook = Board("k3r3/8/8/8/8/8/4R3/4K3 w - - 8 12");
  if (!ExpectLegality(pinned_rook, "e2d2", false) ||
      !ExpectLegality(pinned_rook, "e2e8", true)) {
    return 1;
  }

  // All six knight moves open the e-file. Only the king can move.
  const auto pinned_knight = Board("k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1");
  if (!ExpectLegalMoves(pinned_knight, {"e1d1", "e1d2", "e1f1", "e1f2"})) {
    return 1;
  }

  // Blocking the rook still leaves the bishop on b4 giving check.
  const auto double_check = Board("4r2k/8/8/8/1b6/8/R7/4K3 w - - 0 1");
  if (!ExpectLegalMoves(double_check, {"e1d1", "e1f1", "e1f2"}) ||
      !ExpectLegality(double_check, "a2e2", false) ||
      !ExpectLegality(double_check, "e1f1", true)) {
    return 1;
  }

  // Taking on g6 clears both f5 and g5. The rook on h5 then sees our king.
  const auto en_passant_exposes_king = Board("k7/8/8/4KPpr/8/8/8/8 w - g6 0 2");
  const auto en_passant_escapes_check =
      Board("k7/8/8/3pP3/4K3/8/8/8 w - d6 0 2");
  if (!ExpectLegalMoves(
          en_passant_exposes_king,
          {"e5d4", "e5d5", "e5d6", "e5e4", "e5e6", "e5f6", "f5f6"}) ||
      !ExpectLegality(en_passant_exposes_king, "f5g6", false) ||
      !ExpectLegality(en_passant_escapes_check, "e5d6", true)) {
    return 1;
  }

  // A move saved from another position can have the right squares but
  // take the wrong pawn.
  const auto capture = Board("k7/8/3p4/4P3/4K3/8/8/8 w - - 0 2");
  const auto stale_capture = Move::FromUci("e5d6", capture).value();
  const auto stale_en_passant =
      Move::FromUci("e5d6", en_passant_escapes_check).value();
  if (!ExpectLegality(en_passant_escapes_check, stale_capture, false) ||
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
  const auto only_promotion = Board("7k/5Q2/6K1/8/8/8/p7/8 b - - 0 1");
  if (!ExpectLegalMoves(only_promotion, {"a2a1n", "a2a1b", "a2a1r", "a2a1q"})) {
    return 1;
  }
  for (const auto& position : {checkmate, stalemate}) {
    if (HasLegalMove(position)) {
      std::cerr << "Expected no legal reply\n";
      return 1;
    }
    std::vector<Move> moves{Move::FromUci("e2e4", start).value()};
    GenerateLegalMoves(position, moves);
    if (!moves.empty()) {
      std::cerr << "Unexpected escape " << moves.front().ToUci() << '\n';
      return 1;
    }
  }
}
