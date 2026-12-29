#include "rules/move_generation.hpp"

#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"

namespace {

using stonewall::GeneratePseudoLegalMoves;
using stonewall::Move;
using stonewall::Position;

bool ExpectMoves(const Position& position, std::string_view origin,
                 std::initializer_list<std::string_view> expected) {
  // A caller can reuse a buffer that still holds the previous turn's moves.
  std::vector<Move> moves{Move::FromUci("e2e4", Position{}).value()};
  GeneratePseudoLegalMoves(position, moves);
  std::vector<std::string_view> missing(expected);
  for (const Move move : moves) {
    const auto uci = move.ToUci();
    if (!stonewall::IsPseudoLegal(position, move) ||
        Move::FromUci(uci, position) != move) {
      std::cerr << "Invalid generated move " << uci << '\n';
      return false;
    }
    if (!origin.empty() && !uci.starts_with(origin)) {
      continue;
    }
    const auto found = std::find(missing.begin(), missing.end(), uci);
    if (found == missing.end()) {
      std::cerr << "Unexpected or duplicate move " << uci << '\n';
      return false;
    }
    missing.erase(found);
  }
  if (!missing.empty()) {
    std::cerr << "Missing move " << missing.front() << '\n';
    return false;
  }
  return true;
}

Position Board(std::string_view fen) {
  return Position::FromFen(fen).value();
}

}  // namespace

int main() {
  if (!ExpectMoves(Position{}, "",
                   {"a2a3", "a2a4", "b2b3", "b2b4", "c2c3", "c2c4", "d2d3",
                    "d2d4", "e2e3", "e2e4", "f2f3", "f2f4", "g2g3", "g2g4",
                    "h2h3", "h2h4", "b1a3", "b1c3", "g1f3", "g1h3"})) {
    return 1;
  }

  const auto empty = Board("8/8/8/8/8/8/8/8 w - - 0 1");
  const auto black_pawn = Board("4k3/4p3/8/8/8/8/8/4K3 b - - 0 1");
  if (!ExpectMoves(empty, "", {}) ||
      !ExpectMoves(black_pawn, "e7", {"e7e6", "e7e5"})) {
    return 1;
  }

  const auto blocked_pawns = Board("7k/8/8/8/6p1/2npP3/3P2P1/4K3 w - - 0 1");
  if (!ExpectMoves(blocked_pawns, "d2", {"d2c3"}) ||
      !ExpectMoves(blocked_pawns, "g2", {"g2g3"})) {
    return 1;
  }

  // All six moves expose our king. We filter those out when we check legality.
  const auto pinned_knight = Board("k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1");
  if (!ExpectMoves(pinned_knight, "e2",
                   {"e2c1", "e2c3", "e2d4", "e2f4", "e2g1", "e2g3"})) {
    return 1;
  }

  const auto blocked_rook = Board("8/8/3k4/8/1P1R1p2/8/3P4/4K3 w - - 0 1");
  if (!ExpectMoves(blocked_rook, "d4",
                   {"d4c4", "d4d3", "d4d5", "d4e4", "d4f4"})) {
    return 1;
  }

  const auto white_promotion = Board("1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1");
  const auto black_promotion = Board("4k3/8/8/8/8/8/7p/4K1R1 b - - 0 1");
  if (!ExpectMoves(white_promotion, "a7",
                   {"a7a8n", "a7a8b", "a7a8r", "a7a8q", "a7b8n", "a7b8b",
                    "a7b8r", "a7b8q"}) ||
      !ExpectMoves(black_promotion, "h2",
                   {"h2h1n", "h2h1b", "h2h1r", "h2h1q", "h2g1n", "h2g1b",
                    "h2g1r", "h2g1q"})) {
    return 1;
  }

  const auto white_en_passant = Board("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2");
  const auto black_en_passant = Board("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 2");
  const auto missing_enemy_pawn = Board("4k3/8/8/4P3/8/8/8/4K3 w - d6 0 2");
  if (!ExpectMoves(white_en_passant, "e5", {"e5e6", "e5d6"}) ||
      !ExpectMoves(black_en_passant, "d4", {"d4d3", "d4e3"}) ||
      !ExpectMoves(missing_enemy_pawn, "e5", {"e5e6"})) {
    return 1;
  }

  // The rook attacks f1. We still expect the kingside castle here.
  const auto castling_through_check =
      Board("4kr2/8/8/8/8/8/8/R3K2R w KQ - 0 1");
  const auto blocked_castling = Board("4k3/8/8/8/8/8/8/RN2KB1R w KQ - 0 1");
  const auto missing_rooks = Board("4k3/8/8/8/8/8/8/4K3 w KQ - 0 1");
  const auto black_queenside_only = Board("r3k2r/8/8/8/8/8/8/4K3 b q - 0 1");
  if (!ExpectMoves(castling_through_check, "e1",
                   {"e1d1", "e1d2", "e1e2", "e1f2", "e1f1", "e1g1", "e1c1"}) ||
      !ExpectMoves(blocked_castling, "e1", {"e1d1", "e1d2", "e1e2", "e1f2"}) ||
      !ExpectMoves(missing_rooks, "e1",
                   {"e1d1", "e1d2", "e1e2", "e1f2", "e1f1"}) ||
      !ExpectMoves(black_queenside_only, "e8",
                   {"e8d8", "e8d7", "e8e7", "e8f7", "e8f8", "e8c8"})) {
    return 1;
  }
}
