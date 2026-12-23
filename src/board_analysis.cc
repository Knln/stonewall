#include <iostream>
#include <string>
#include <vector>

#include "move_generation.h"
#include "move_play.h"
#include "search.h"

namespace stonewall {
namespace {

void PrintAnalysis(Position& position) {
  const Analysis result = Search(position, 2);
  const std::string best = result.best_move ? result.best_move->ToUci() : "";
  const int white_score = position.side_to_move == Colour::white
                              ? result.score
                              : -result.score;
  std::cout << R"({"board":")";
  for (int index = 0; index < 64; ++index) {
    const auto square = Square::from_bit_index(index).value();
    const auto piece = position.piece_on(square);
    std::cout << (piece ? piece->fen_symbol() : '.');
  }
  std::cout << R"(","score":)" << white_score
            << R"(,"best":")" << best
            << R"(","check":)" << std::boolalpha << InCheck(position)
            << R"(,"moves":[)";
  std::vector<Move> moves;
  GenerateLegalMoves(position, moves);
  const char* separator = "";
  for (const Move move : moves) {
    std::cout << separator << '"' << move.ToUci() << '"';
    separator = ",";
  }
  std::cout << "]}\n";
}

}  // namespace
}  // namespace stonewall

int main(int argc, char* argv[]) {
  stonewall::Position position;
  for (int i = 1; i < argc; ++i) {
    const auto move = stonewall::Move::FromUci(argv[i], position);
    if (!move || !stonewall::MakeMove(position, *move)) {
      return 1;
    }
  }
  stonewall::PrintAnalysis(position);
}
