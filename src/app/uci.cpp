#include "app/uci.hpp"

#include <algorithm>
#include <chrono>
#include <istream>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "rules/game_history.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"
#include "search/search.hpp"

namespace stonewall {
namespace {

using std::chrono::milliseconds;
using std::chrono::steady_clock;

struct Game {
  Position position;
  GameHistory history{position};
};

// position startpos|fen FEN [moves MOVE...]
std::optional<Game> ReadPosition(std::istream& command) {
  Position position;
  std::string word;
  command >> word;
  if (word == "fen") {
    std::string fen;
    while (command >> word && word != "moves") {
      fen += fen.empty() ? word : ' ' + word;
    }
    const auto from_fen = Position::FromFen(fen);
    if (!from_fen || !from_fen->king_square(Colour::kWhite) ||
        !from_fen->king_square(Colour::kBlack)) {
      return std::nullopt;
    }
    position = *from_fen;
  } else if (word != "startpos") {
    return std::nullopt;
  }

  Game game{position};
  while (command >> word) {
    if (word == "moves") {
      continue;
    }
    const auto move = Move::FromUci(word, game.position);
    if (!move || !MakeMove(game.position, *move)) {
      return std::nullopt;
    }
    game.history.Push(game.position);
  }
  return game;
}

struct Limits {
  // Deep enough that the clock stops us first.
  unsigned depth = 64;
  std::optional<steady_clock::time_point> deadline;
};

Limits ReadLimits(std::istream& command, Colour side_to_move) {
  const auto now = steady_clock::now();
  const bool is_white = side_to_move == Colour::kWhite;
  std::optional<long long> depth, move_time, remaining;
  long long increment = 0;
  // Most games are over within 30 more moves.
  long long moves_to_go = 30;
  std::string name;
  while (command >> name) {
    long long value = 0;
    if (name == "infinite" || name == "ponder" || !(command >> value)) {
      break;
    }
    if (name == "depth") {
      depth = value;
    } else if (name == "movetime") {
      move_time = value;
    } else if (name == (is_white ? "wtime" : "btime")) {
      remaining = value;
    } else if (name == (is_white ? "winc" : "binc")) {
      increment = value;
    } else if (name == "movestogo") {
      moves_to_go = std::max(value, 1LL);
    }
  }

  Limits limits;
  if (move_time) {
    limits.deadline = now + milliseconds{*move_time};
  } else if (remaining) {
    // Leave time for the reply to reach the other side.
    constexpr long long kReplyTime = 50;
    limits.deadline =
        now + milliseconds{std::min(*remaining / moves_to_go + increment,
                                    *remaining - kReplyTime)};
  }
  if (depth) {
    limits.depth = static_cast<unsigned>(std::clamp(*depth, 1LL, 64LL));
  } else if (!limits.deadline) {
    // We can't be interrupted, so a search without a limit would never end.
    limits.depth = 6;
  }
  return limits;
}

// UCI can't claim a draw. Play the move that leads to one instead, and the
// other side will see it on the board.
std::string MoveToPlay(const Game& game, const Analysis& result) {
  if (result.best_move) {
    return result.best_move->ToUci();
  }
  if (result.draw_claim && result.draw_claim->intended_move) {
    return result.draw_claim->intended_move->ToUci();
  }
  std::vector<Move> legal_moves;
  GenerateLegalMoves(game.position, legal_moves);
  return legal_moves.empty() ? "0000" : legal_moves.front().ToUci();
}

}  // namespace

void RunUci(std::istream& input, std::ostream& output) {
  Game game;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream command{line};
    std::string name;
    command >> name;
    if (name == "uci") {
      output << "id name Stonewall\nid author Kevin\nuciok\n";
    } else if (name == "isready") {
      output << "readyok\n";
    } else if (name == "ucinewgame") {
      game = Game{};
    } else if (name == "position") {
      if (auto next = ReadPosition(command)) {
        game = std::move(*next);
      } else {
        output << "info string ignored invalid position: " << line << '\n';
      }
    } else if (name == "go") {
      const auto start = steady_clock::now();
      const Limits limits = ReadLimits(command, game.position.side_to_move);
      const Analysis result =
          Search(game.position, game.history, limits.depth, limits.deadline);
      const auto elapsed =
          std::chrono::duration_cast<milliseconds>(steady_clock::now() - start);
      output << "info depth " << result.depth << " score cp " << result.score
             << " nodes " << result.nodes << " time " << elapsed.count()
             << "\nbestmove " << MoveToPlay(game, result) << '\n';
    } else if (name == "quit") {
      return;
    }
    output.flush();
  }
}

}  // namespace stonewall
