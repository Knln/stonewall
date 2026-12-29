#include "position/chess_position.hpp"

#include <initializer_list>
#include <iostream>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

namespace {

using stonewall::Bitboard;
using stonewall::Colour;
using stonewall::Piece;
using stonewall::PieceType;
using stonewall::Position;
using stonewall::Square;

Bitboard Squares(std::initializer_list<std::string_view> coordinates) {
  Bitboard result{};
  for (const auto coordinate : coordinates) {
    result |= Square::FromAlgebraic(coordinate).value().mask();
  }
  return result;
}

bool ExpectAttacks(const Position& position, std::string_view origin,
                   Bitboard expected) {
  const auto actual =
      position.AttacksFrom(Square::FromAlgebraic(origin).value());
  if (actual != expected) {
    std::cerr << "Wrong attacks from " << origin << '\n';
    return false;
  }
  return true;
}

// Both queries use the same tables. If a table is wrong they can still
// agree, so we spell out the expected squares in the tests as well.
bool AttackQueriesAgree(const Position& position, std::string_view name) {
  for (const auto colour : {Colour::kWhite, Colour::kBlack}) {
    const Bitboard attacks = position.AttacksBy(colour);
    for (int index = 0; index < 64; ++index) {
      const auto target = Square::FromBitIndex(index).value();
      const bool expected = (attacks & target.mask()) != 0;
      if (position.IsSquareAttacked(target, colour) != expected) {
        const auto side = colour == Colour::kWhite ? "white" : "black";
        std::cerr << name << ": wrong " << side << " attack on "
                  << target.ToAlgebraic() << '\n';
        return false;
      }
    }
  }
  return true;
}

}  // namespace

int main() {
  if (!AttackQueriesAgree(Position{}, "Starting position")) {
    return 1;
  }

  const auto central_knight =
      Position::FromFen("7k/8/8/8/3N4/8/8/K7 w - - 0 1").value();
  const auto knight_attacks =
      Squares({"b3", "b5", "c2", "c6", "e2", "e6", "f3", "f5"});
  if (!ExpectAttacks(central_knight, "d4", knight_attacks) ||
      !AttackQueriesAgree(central_knight, "Knight on d4")) {
    return 1;
  }

  const auto central_king =
      Position::FromFen("7k/8/8/8/3K4/8/8/8 w - - 0 1").value();
  const auto king_attacks =
      Squares({"c3", "c4", "c5", "d3", "d5", "e3", "e4", "e5"});
  if (!ExpectAttacks(central_king, "d4", king_attacks) ||
      !AttackQueriesAgree(central_king, "King on d4")) {
    return 1;
  }

  const auto edges =
      Position::FromFen("n6k/5p1p/8/8/8/8/P1P5/K6N w - - 0 1").value();
  if (!ExpectAttacks(edges, "a1", Squares({"a2", "b1", "b2"})) ||
      !ExpectAttacks(edges, "h8", Squares({"g7", "g8", "h7"})) ||
      !ExpectAttacks(edges, "h1", Squares({"f2", "g3"})) ||
      !ExpectAttacks(edges, "a8", Squares({"b6", "c7"})) ||
      !ExpectAttacks(edges, "a2", Squares({"b3"})) ||
      !ExpectAttacks(edges, "h7", Squares({"g6"})) ||
      !ExpectAttacks(edges, "c2", Squares({"b3", "d3"})) ||
      !ExpectAttacks(edges, "f7", Squares({"e6", "g6"})) ||
      !ExpectAttacks(edges, "d4", 0) ||
      !AttackQueriesAgree(edges, "Board edges")) {
    return 1;
  }

  const auto white_attacks =
      Squares({"a2", "b1", "b2", "f2", "g3", "b3", "d3"});
  const auto black_attacks =
      Squares({"g7", "g8", "h7", "b6", "c7", "g6", "e6"});
  if (edges.AttacksBy(Colour::kWhite) != white_attacks ||
      edges.AttacksBy(Colour::kBlack) != black_attacks) {
    std::cerr << "Wrong combined attacks by colour\n";
    return 1;
  }

  auto blocked =
      Position::FromFen("7k/8/1P1p1p2/8/1p1R1P2/8/1p1P1P2/4K3 b - - 0 1")
          .value();
  const auto d4 = Square::FromAlgebraic("d4").value();
  const auto rook_attacks =
      Squares({"d5", "d6", "d3", "d2", "c4", "b4", "e4", "f4"});
  const auto bishop_attacks =
      Squares({"c5", "b6", "e5", "f6", "c3", "b2", "e3", "f2"});
  if (!ExpectAttacks(blocked, "d4", rook_attacks) ||
      !AttackQueriesAgree(blocked, "Blocked rook")) {
    return 1;
  }
  blocked.set_piece(d4, Piece{Colour::kWhite, PieceType::kBishop});
  if (!ExpectAttacks(blocked, "d4", bishop_attacks) ||
      !AttackQueriesAgree(blocked, "Blocked bishop")) {
    return 1;
  }
  blocked.set_piece(d4, Piece{Colour::kWhite, PieceType::kQueen});
  if (!ExpectAttacks(blocked, "d4", rook_attacks | bishop_attacks) ||
      !AttackQueriesAgree(blocked, "Blocked queen")) {
    return 1;
  }

  const auto pinned_knight =
      Position::FromFen("k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1").value();
  if (!AttackQueriesAgree(pinned_knight, "Pinned knight")) {
    return 1;
  }
  const auto black_rook = Squares({"a8", "b8", "c8", "d8", "f8", "g8", "h8",
                                   "e7", "e6", "e5", "e4", "e3", "e2"});
  const auto black_king = Squares({"a7", "b7", "b8"});
  if (!ExpectAttacks(pinned_knight, "e8", black_rook) ||
      pinned_knight.AttacksBy(Colour::kBlack) != (black_rook | black_king)) {
    std::cerr << "Wrong black attacks along the pin\n";
    return 1;
  }
  const auto knight = Squares({"c1", "c3", "d4", "f4", "g1", "g3"});
  const auto king = Squares({"d1", "d2", "e2", "f1", "f2"});
  if (!ExpectAttacks(pinned_knight, "e2", knight) ||
      pinned_knight.AttacksBy(Colour::kWhite) != (knight | king)) {
    std::cerr << "Pinned knight missing from white attacks\n";
    return 1;
  }
}
