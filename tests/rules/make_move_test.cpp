#include "rules/move_play.hpp"

#include <initializer_list>
#include <iostream>
#include <limits>
#include <string_view>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"

namespace {

using stonewall::MakeMove;
using stonewall::Move;
using stonewall::Position;
using stonewall::UndoState;
using stonewall::UnmakeMove;

struct Step {
  std::string_view uci;
  std::string_view expected_fen;
};

bool ExpectRoundTrip(std::string_view starting_fen,
                     std::initializer_list<Step> line) {
  struct PlayedMove {
    std::string_view uci;
    Position before;
    UndoState undo;
  };

  Position position = Position::FromFen(starting_fen).value();
  std::vector<PlayedMove> history;
  for (const auto& [uci, expected_fen] : line) {
    const auto move = Move::FromUci(uci, position);
    if (!move) {
      std::cerr << "Couldn't parse " << uci << '\n';
      return false;
    }

    const Position before = position;
    const auto undo = MakeMove(position, *move);
    if (!undo || position != Position::FromFen(expected_fen).value()) {
      std::cerr << "Expected " << expected_fen << " after " << uci << '\n';
      return false;
    }
    history.push_back({uci, before, *undo});
  }

  // Getting back to the start can hide a mistake halfway through the line.
  while (!history.empty()) {
    const auto& last = history.back();
    UnmakeMove(position, last.undo);
    if (position != last.before) {
      std::cerr << "Wrong position after undoing " << last.uci << '\n';
      return false;
    }
    history.pop_back();
  }
  return true;
}

}  // namespace

int main() {
  Position clocks;
  clocks.side_to_move = stonewall::Colour::kBlack;
  clocks.halfmove_clock = clocks.fullmove_number =
      std::numeric_limits<unsigned>::max();
  const Position before = clocks;
  const auto undo = MakeMove(clocks, Move::FromUci("g8f6", clocks).value());
  if (!undo || clocks.halfmove_clock != before.halfmove_clock ||
      clocks.fullmove_number != before.fullmove_number) {
    std::cerr << "Move counter wrapped around\n";
    return 1;
  }
  UnmakeMove(clocks, *undo);
  if (clocks != before) {
    std::cerr << "Lost a move counter on undo\n";
    return 1;
  }

  // The first en passant target expires. We take the second one.
  if (!ExpectRoundTrip("4k1n1/2pp4/8/8/8/8/4P3/4K3 w - - 7 15",
                       {
                           {"e2e4", "4k1n1/2pp4/8/8/4P3/8/8/4K3 b - e3 0 15"},
                           {"g8f6", "4k3/2pp4/5n2/8/4P3/8/8/4K3 w - - 1 16"},
                           {"e4e5", "4k3/2pp4/5n2/4P3/8/8/8/4K3 b - - 0 16"},
                           {"d7d5", "4k3/2p5/5n2/3pP3/8/8/8/4K3 w - d6 0 17"},
                           {"e5d6", "4k3/2p5/3P1n2/8/8/8/8/4K3 b - - 0 17"},
                           {"c7d6", "4k3/8/3p1n2/8/8/8/8/4K3 w - - 0 18"},
                       }) ||
      !ExpectRoundTrip("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 2",
                       {
                           {"d4e3", "4k3/8/8/8/8/4p3/8/4K3 w - - 0 3"},
                       })) {
    return 1;
  }

  constexpr std::string_view kCastlingFen =
      "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 3 9";
  if (!ExpectRoundTrip(kCastlingFen,
                       {
                           {"e1g1", "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 4 9"},
                           {"e8c8", "2kr3r/8/8/8/8/8/8/R4RK1 w - - 5 10"},
                       }) ||
      !ExpectRoundTrip(kCastlingFen,
                       {
                           {"e1c1", "r3k2r/8/8/8/8/8/8/2KR3R b kq - 4 9"},
                           {"e8g8", "r4rk1/8/8/8/8/8/8/2KR3R w - - 5 10"},
                       })) {
    return 1;
  }

  // Both sides lose the right to castle queenside in the same move.
  if (!ExpectRoundTrip(kCastlingFen,
                       {
                           {"a1a8", "R3k2r/8/8/8/8/8/8/4K2R b Kk - 0 9"},
                       })) {
    return 1;
  }

  constexpr std::string_view kWhitePromotionFen =
      "r3k3/1P6/8/8/8/8/8/4K3 w q - 0 9";
  constexpr std::string_view kBlackPromotionFen =
      "4k3/8/8/8/8/8/6p1/4K2R b K - 0 9";
  if (!ExpectRoundTrip(kWhitePromotionFen,
                       {
                           {"b7a8q", "Q3k3/8/8/8/8/8/8/4K3 b - - 0 9"},
                       }) ||
      !ExpectRoundTrip(kWhitePromotionFen,
                       {
                           {"b7b8n", "rN2k3/8/8/8/8/8/8/4K3 b q - 0 9"},
                       }) ||
      !ExpectRoundTrip(kBlackPromotionFen,
                       {
                           {"g2h1b", "4k3/8/8/8/8/8/8/4K2b w - - 0 10"},
                       }) ||
      !ExpectRoundTrip(kBlackPromotionFen,
                       {
                           {"g2g1r", "4k3/8/8/8/8/8/8/4K1rR w K - 0 10"},
                       })) {
    return 1;
  }
}
