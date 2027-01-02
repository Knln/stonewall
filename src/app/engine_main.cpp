#include <charconv>
#include <iostream>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

#include "app/uci.hpp"
#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"
#include "tools/perft.hpp"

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

std::optional<unsigned> ParsePerftDepth(std::string_view text) {
  // The starting position alone exceeds a 64-bit count at depth 14.
  constexpr unsigned kMaxDepth = 13;
  unsigned depth = 0;
  const char* end = text.data() + text.size();
  const auto [parsed_end, error] = std::from_chars(text.data(), end, depth);
  if (error != std::errc{} || parsed_end != end || depth > kMaxDepth) {
    return std::nullopt;
  }
  return depth;
}

int RunPerftCommand(std::span<char* const> arguments) {
  const bool show_nodes_per_move =
      std::string_view{arguments.front()} == "--divide";
  const auto depth = ParsePerftDepth(arguments.size() > 1 ? arguments[1] : "");
  if (!depth) {
    std::cerr << "error: expected a depth from 0 to 13\n";
    return 2;
  }

  stonewall::Position position;
  auto remaining = arguments.subspan(2);
  if (!remaining.empty() && std::string_view{remaining.front()} == "--fen") {
    const std::string_view fen = remaining.size() > 1 ? remaining[1] : "";
    const auto fen_position = stonewall::Position::FromFen(fen);
    if (!fen_position ||
        !fen_position->king_square(stonewall::Colour::kWhite) ||
        !fen_position->king_square(stonewall::Colour::kBlack)) {
      std::cerr << "error: expected a quoted FEN with both kings\n";
      return 2;
    }
    position = *fen_position;
    remaining = remaining.subspan(2);
  }

  std::vector<stonewall::UndoState> history;
  for (const std::string_view argument : remaining) {
    if (!PlayMove(position, history, argument)) {
      return 2;
    }
  }

  const auto result = stonewall::Perft(position, *depth);
  if (!result) {
    std::cerr << "error: " << result.error() << '\n';
    return 1;
  }
  if (show_nodes_per_move) {
    for (const auto& branch : result->branches) {
      std::cout << branch.move.ToUci() << ' ' << branch.nodes << '\n';
    }
  }
  std::cout << "Nodes: " << result->total_nodes << '\n';
  return 0;
}

void PrintPosition(const stonewall::Position& position) {
  for (int rank_index = 7; rank_index >= 0; --rank_index) {
    std::cout << rank_index + 1;
    for (int file_index = 0; file_index < 8; ++file_index) {
      const auto square =
          stonewall::Square::FromFileRank(file_index, rank_index).value();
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
  if (argc == 1) {
    stonewall::RunUci(std::cin, std::cout);
    return 0;
  }
  if (argc > 1 && (std::string_view{argv[1]} == "--perft" ||
                   std::string_view{argv[1]} == "--divide")) {
    return RunPerftCommand({argv + 1, argv + argc});
  }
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
    std::cout << "Usage: stonewall              Start the UCI engine\n"
                 "       stonewall [--board] [--moves] [MOVE|undo]...\n"
                 "       stonewall (--perft|--divide) DEPTH [--fen FEN] "
                 "[MOVE|undo]...\n"
                 "C++23 chess engine.\n"
                 "  --perft    Count legal move sequences at depth 0 to 13\n"
                 "  --divide   Also show each first move and its count\n"
                 "  --help     Show this help\n"
                 "  --version  Show the project version\n"
                 "  --board    Print the board after the given moves\n"
                 "  --moves    List legal moves for the side to move\n"
                 "Example: stonewall --board --moves e2e4 e7e5 undo\n";
  }
}
