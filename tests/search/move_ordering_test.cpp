#include "search/move_ordering.hpp"

#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"
#include "rules/move_play.hpp"

namespace {

using stonewall::Move;
using stonewall::Position;

bool ExpectOrder(const Position& position,
                 std::initializer_list<std::string_view> input,
                 std::initializer_list<std::string_view> expected) {
  std::vector<Move> moves;
  for (const auto uci : input) {
    const auto move = Move::FromUci(uci, position);
    if (!move || !stonewall::IsLegal(position, *move)) {
      std::cerr << "Illegal test move " << uci << '\n';
      return false;
    }
    moves.push_back(*move);
  }
  stonewall::OrderMoves(position, moves);
  if (moves.size() != expected.size()) {
    return false;
  }
  auto next = moves.begin();
  for (const auto uci : expected) {
    if (next->ToUci() != uci) {
      std::cerr << "Expected " << uci << ", got " << next->ToUci() << '\n';
      return false;
    }
    ++next;
  }
  return true;
}

}  // namespace

int main() {
  const auto promotion =
      Position::FromFen("1r4k1/P7/8/1r1q4/2P2N2/8/8/3QK2R w K - 0 1").value();
  const auto en_passant =
      Position::FromFen("6k1/8/5p2/3pP3/5N2/8/8/4K3 w - d6 0 2").value();
  if (!ExpectOrder(promotion,
                   {"e1g1", "c4b5", "d1d5", "a7a8n", "c4c5", "f4d5", "a7a8b",
                    "a7a8q", "c4d5", "a7a8r", "a7b8q"},
                   {"a7b8q", "a7a8q", "a7a8r", "a7a8b", "a7a8n", "c4d5", "f4d5",
                    "d1d5", "c4b5", "e1g1", "c4c5"}) ||
      !ExpectOrder(en_passant, {"f4d5", "e5f6", "e5d6"},
                   {"e5f6", "e5d6", "f4d5"})) {
    return 1;
  }
}
