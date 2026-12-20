#include "chess_move.h"

#include <iostream>
#include <optional>
#include <string_view>

namespace {

using stonewall::Move;
using stonewall::MoveType;
using stonewall::PieceType;
using stonewall::Position;

bool ExpectMove(const Position& position, std::string_view uci, MoveType type,
                std::optional<PieceType> promotion = std::nullopt) {
  const auto move = Move::FromUci(uci, position);
  if (!move ||
      move->from().to_algebraic() != uci.substr(0, 2) ||
      move->to().to_algebraic() != uci.substr(2, 2) ||
      move->type() != type ||
      move->promotion() != promotion ||
      move->ToUci() != uci ||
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
      Position::decode_fen("4k3/8/3p4/4P3/8/8/8/4K3 w - - 0 2").value();
  const auto white_ep =
      Position::decode_fen("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2").value();
  const auto black_ep =
      Position::decode_fen("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 2").value();
  if (!ExpectMove(start, "e2e4", MoveType::kNormal) ||
      !ExpectMove(capture, "e5d6", MoveType::kNormal) ||
      !ExpectMove(white_ep, "e5d6", MoveType::kEnPassant) ||
      !ExpectMove(black_ep, "d4e3", MoveType::kEnPassant)) {
    return 1;
  }

  // Same coordinates. We take the pawn on d6 normally and on d5 en passant.
  if (Move::FromUci("e5d6", capture) == Move::FromUci("e5d6", white_ep)) {
    std::cerr << "En passant compared equal to a normal capture\n";
    return 1;
  }

  auto missing_pawn = white_ep;
  missing_pawn.set_piece(*stonewall::Square::from_algebraic("d5"),
                         std::nullopt);
  auto expired = white_ep;
  expired.en_passant_square.reset();
  if (Move::FromUci("e5d6", missing_pawn) || Move::FromUci("e5d6", expired)) {
    std::cerr << "Accepted invalid en passant capture\n";
    return 1;
  }

  const auto white_castle =
      Position::decode_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1").value();
  const auto black_castle =
      Position::decode_fen("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1").value();
  if (!ExpectMove(white_castle, "e1g1", MoveType::kCastling) ||
      !ExpectMove(white_castle, "e1c1", MoveType::kCastling) ||
      !ExpectMove(black_castle, "e8g8", MoveType::kCastling) ||
      !ExpectMove(black_castle, "e8c8", MoveType::kCastling)) {
    return 1;
  }

  const auto white =
      Position::decode_fen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1").value();
  const auto black =
      Position::decode_fen("4k3/8/8/8/8/8/6p1/4K2R b - - 0 1").value();
  const auto promotion = MoveType::kPromotion;
  if (!ExpectMove(white, "a7a8q", promotion, PieceType::queen) ||
      !ExpectMove(white, "a7a8r", promotion, PieceType::rook) ||
      !ExpectMove(white, "a7a8b", promotion, PieceType::bishop) ||
      !ExpectMove(white, "a7a8n", promotion, PieceType::knight) ||
      !ExpectMove(black, "g2h1q", promotion, PieceType::queen) ||
      !ExpectMove(black, "g2h1r", promotion, PieceType::rook) ||
      !ExpectMove(black, "g2h1b", promotion, PieceType::bishop) ||
      !ExpectMove(black, "g2h1n", promotion, PieceType::knight)) {
    return 1;
  }

  for (const auto uci : {"", "e2e", "e2e4qq", "E2e4", "e2i4", "e2e9", "0000",
                         "e2e2", "e3e4", "e7e5", "e1e2", "e2e4q", "g1f3n"}) {
    if (Move::FromUci(uci, start)) {
      std::cerr << "Accepted invalid move '" << uci << "'\n";
      return 1;
    }
  }

  for (const auto uci :
       {"a7a8", "a7a8p", "a7a8k", "a7a8Q", "a7a8x", "a7b8q"}) {
    if (Move::FromUci(uci, white)) {
      std::cerr << "Accepted invalid promotion " << uci << '\n';
      return 1;
    }
  }
}
