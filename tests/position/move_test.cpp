#include "position/chess_move.hpp"

#include <initializer_list>
#include <iostream>
#include <optional>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"

namespace {

using stonewall::Move;
using stonewall::MoveType;
using stonewall::PieceType;
using stonewall::Position;

bool ExpectMove(const Position& position, std::string_view uci, MoveType type,
                std::optional<PieceType> promotion = std::nullopt) {
  const auto move = Move::FromUci(uci, position);
  if (!move || move->from().ToAlgebraic() != uci.substr(0, 2) ||
      move->to().ToAlgebraic() != uci.substr(2, 2) || move->type() != type ||
      move->promotion() != promotion || move->ToUci() != uci ||
      Move::FromUci(move->ToUci(), position) != move) {
    std::cerr << "Wrong move for " << uci << '\n';
    return false;
  }
  return true;
}

}  // namespace

int main() {
  const Position start{};
  const auto capture =
      Position::FromFen("4k3/8/3p4/4P3/8/8/8/4K3 w - - 0 2").value();
  const auto white_en_passant =
      Position::FromFen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2").value();
  const auto black_en_passant =
      Position::FromFen("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 2").value();
  if (!ExpectMove(start, "e2e4", MoveType::kNormal) ||
      !ExpectMove(capture, "e5d6", MoveType::kNormal) ||
      !ExpectMove(white_en_passant, "e5d6", MoveType::kEnPassant) ||
      !ExpectMove(black_en_passant, "d4e3", MoveType::kEnPassant)) {
    return 1;
  }

  // Same coordinates. We take the pawn on d6 normally and on d5 en passant.
  if (Move::FromUci("e5d6", capture) ==
      Move::FromUci("e5d6", white_en_passant)) {
    std::cerr << "En passant compared equal to a normal capture\n";
    return 1;
  }

  auto missing_pawn = white_en_passant;
  missing_pawn.set_piece(*stonewall::Square::FromAlgebraic("d5"), std::nullopt);
  auto expired = white_en_passant;
  expired.en_passant_target_square.reset();
  if (Move::FromUci("e5d6", missing_pawn) || Move::FromUci("e5d6", expired)) {
    std::cerr << "Accepted invalid en passant capture\n";
    return 1;
  }

  const auto white_castle =
      Position::FromFen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1").value();
  const auto black_castle =
      Position::FromFen("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1").value();
  if (!ExpectMove(white_castle, "e1g1", MoveType::kCastling) ||
      !ExpectMove(white_castle, "e1c1", MoveType::kCastling) ||
      !ExpectMove(black_castle, "e8g8", MoveType::kCastling) ||
      !ExpectMove(black_castle, "e8c8", MoveType::kCastling)) {
    return 1;
  }

  const auto white_promotion =
      Position::FromFen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1").value();
  const auto black_promotion =
      Position::FromFen("4k3/8/8/8/8/8/6p1/4K2R b - - 0 1").value();
  const auto promotion = MoveType::kPromotion;
  if (!ExpectMove(white_promotion, "a7a8q", promotion, PieceType::kQueen) ||
      !ExpectMove(white_promotion, "a7a8r", promotion, PieceType::kRook) ||
      !ExpectMove(white_promotion, "a7a8b", promotion, PieceType::kBishop) ||
      !ExpectMove(white_promotion, "a7a8n", promotion, PieceType::kKnight) ||
      !ExpectMove(black_promotion, "g2h1q", promotion, PieceType::kQueen) ||
      !ExpectMove(black_promotion, "g2h1r", promotion, PieceType::kRook) ||
      !ExpectMove(black_promotion, "g2h1b", promotion, PieceType::kBishop) ||
      !ExpectMove(black_promotion, "g2h1n", promotion, PieceType::kKnight)) {
    return 1;
  }

  for (const auto uci : {"", "e2e", "e2e4qq", "E2e4", "e2i4", "e2e9", "0000",
                         "e2e2", "e3e4", "e7e5", "e1e2", "e2e4q", "g1f3n"}) {
    if (Move::FromUci(uci, start)) {
      std::cerr << "Accepted invalid move '" << uci << "'\n";
      return 1;
    }
  }

  for (const auto uci : {"a7a8", "a7a8p", "a7a8k", "a7a8Q", "a7a8x", "a7b8q"}) {
    if (Move::FromUci(uci, white_promotion)) {
      std::cerr << "Accepted invalid promotion " << uci << '\n';
      return 1;
    }
  }
}
