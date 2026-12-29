#include "tools/perft.hpp"

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string_view>

#include "position/chess_position.hpp"

namespace {

using stonewall::Perft;
using stonewall::Position;

bool ExpectCounts(std::string_view position_name, const Position& position,
                  std::initializer_list<std::uint64_t> expected_nodes) {
  unsigned depth = 0;
  for (const auto expected_count : expected_nodes) {
    const auto result = Perft(position, depth);
    if (!result) {
      std::cerr << position_name << " at depth " << depth << ": "
                << result.error() << '\n';
      return false;
    }
    if (result->total_nodes != expected_count) {
      std::cerr << position_name << " at depth " << depth << " expected "
                << expected_count << " nodes, got " << result->total_nodes
                << '\n';
      for (const auto& branch : result->branches) {
        std::cerr << branch.move.ToUci() << ' ' << branch.nodes << '\n';
      }
      return false;
    }
    ++depth;
  }
  return true;
}

Position Board(std::string_view fen) {
  return Position::FromFen(fen).value();
}

}  // namespace

int main() {
  // Positions 1 to 6 from https://www.chessprogramming.org/Perft_Results
  const auto kiwipete = Board(
      "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
  const auto rook_endgame = Board("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
  const auto king_in_check =
      Board("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1");
  const auto promotion =
      Board("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
  const auto middlegame = Board(
      "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 "
      "w - - 0 10");
  const auto mate = Board("7k/6Q1/5K2/8/8/8/8/8 b - - 0 1");
  const auto stalemate = Board("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");

  if (!ExpectCounts("Start", Position{}, {1, 20, 400, 8902, 197281, 4865609}) ||
      !ExpectCounts("Kiwipete", kiwipete, {1, 48, 2039, 97862}) ||
      !ExpectCounts("Rook endgame", rook_endgame, {1, 14, 191, 2812, 43238}) ||
      !ExpectCounts("In check", king_in_check, {1, 6, 264, 9467}) ||
      !ExpectCounts("Promotion", promotion, {1, 44, 1486, 62379}) ||
      !ExpectCounts("Middlegame", middlegame, {1, 46, 2079, 89890}) ||
      !ExpectCounts("Mate", mate, {1, 0, 0}) ||
      !ExpectCounts("Stalemate", stalemate, {1, 0, 0})) {
    return 1;
  }
}
