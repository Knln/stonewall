#include <iostream>
#include <string_view>
#include <vector>

#include "chess_move.h"
#include "chess_position.hpp"
#include "move_generation.h"
#include "move_play.h"

namespace {

bool PlayMove(stonewall::Position& position,
              std::vector<stonewall::UndoState>& history,
              std::string_view argument) {
  if (argument == "undo") {
    if (history.empty()) {
      std::cerr << "error: no move to undo\n";
      return false;
    }
    stonewall::UnmakeMove(position, history.back());
    history.pop_back();
    return true;
  }

  const auto move = stonewall::Move::FromUci(argument, position);
  if (move) {
    if (const auto undo = stonewall::MakeMove(position, *move)) {
      history.push_back(*undo);
      return true;
    }
  }
  std::cerr << "error: invalid or illegal move: " << argument << '\n';
  return false;
}

void PrintPosition(const stonewall::Position& position) {
  for (int rank_index = 7; rank_index >= 0; --rank_index) {
    std::cout << rank_index + 1;
    for (int file_index = 0; file_index < 8; ++file_index) {
      const auto square =
          stonewall::Square::from_file_rank(file_index, rank_index).value();
      const auto piece = position.piece_on(square);
      std::cout << ' ' << (piece ? piece->fen_symbol() : '.');
    }
    std::cout << '\n';
  }
  std::cout << "  a b c d e f g h\n";
}

void PrintLegalMoves(const stonewall::Position& position) {
  std::vector<stonewall::Move> moves;
  stonewall::GenerateLegalMoves(position, moves);
  for (const auto move : moves) {
    std::cout << move.ToUci() << '\n';
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  bool show_version = false;
  bool show_board = false;
  bool show_moves = false;
  stonewall::Position position;
  std::vector<stonewall::UndoState> history;
  for (int argument_index = 1; argument_index < argc; ++argument_index) {
    const std::string_view argument{argv[argument_index]};
    if (argument == "--version") {
      show_version = true;
    } else if (argument == "--board") {
      show_board = true;
    } else if (argument == "--moves") {
      show_moves = true;
    } else if ((show_board || show_moves) && !argument.starts_with("-")) {
      if (!PlayMove(position, history, argument)) {
        return 2;
      }
    } else if (argument != "--help") {
      std::cerr << "error: unknown argument: " << argument << '\n';
      return 2;
    }
  }

  if (show_version) {
    std::cout << "Stonewall " << STONEWALL_VERSION << '\n';
  } else if (show_board || show_moves) {
    if (show_board) {
      PrintPosition(position);
    }
    if (show_moves) {
      PrintLegalMoves(position);
    }
  } else {
    std::cout << "Usage: stonewall [--board] [--moves] [MOVE|undo]...\n"
                 "C++23 chess engine.\n"
                 "  --help     Show this help (also the default)\n"
                 "  --version  Show the project version\n"
                 "  --board    Print the board after the given moves\n"
                 "  --moves    List legal moves for the side to move\n"
                 "Example: stonewall --board --moves e2e4 e7e5 undo\n";
  }
}
