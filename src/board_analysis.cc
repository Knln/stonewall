#include <iostream>
#include <string>
#include <vector>

#include "move_generation.h"
#include "move_play.h"
#include "search.h"

namespace stonewall {
namespace {

void PrintAnalysis(Position& position) {
  constexpr unsigned kSearchDepth = 2;
  const Analysis result = Search(position, kSearchDepth);
  const std::string best_move =
      result.best_move ? result.best_move->ToUci() : "";

  // A positive score on the board always favours White.
  const int white_score =
      position.side_to_move == Colour::kWhite ? result.score : -result.score;
  std::cout << R"({"board":")";
  for (int square_index = 0; square_index < 64; ++square_index) {
    const auto square = Square::FromBitIndex(square_index).value();
    const auto piece = position.piece_on(square);
    std::cout << (piece ? piece->fen_symbol() : '.');
  }
  std::cout << R"(","score":)" << white_score << R"(,"best":")" << best_move
            << R"(","check":)" << std::boolalpha << InCheck(position)
            << R"(,"moves":[)";
  std::vector<Move> legal_moves;
  GenerateLegalMoves(position, legal_moves);
  const char* separator = "";
  for (const Move move : legal_moves) {
    std::cout << separator << '"' << move.ToUci() << '"';
    separator = ",";
  }
  std::cout << "]}\n";
}

}  // namespace
}  // namespace stonewall

int main(int argc, char* argv[]) {
  stonewall::Position position;
  for (int argument_index = 1; argument_index < argc; ++argument_index) {
    const auto move = stonewall::Move::FromUci(argv[argument_index], position);
    if (!move || !stonewall::MakeMove(position, *move)) {
      return 1;
    }
  }
  stonewall::PrintAnalysis(position);
}
