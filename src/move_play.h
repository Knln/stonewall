#ifndef STONEWALL_SRC_MOVE_PLAY_H_
#define STONEWALL_SRC_MOVE_PLAY_H_

#include <optional>

#include "chess_move.h"
#include "chess_position.hpp"

namespace stonewall {

// Keep one record per move. We can't work out the old castling rights or
// the previous en passant target by looking at the board after the move.
struct UndoState {
  Move move;
  Piece moved_piece;
  Square capture_square;
  std::optional<Piece> captured_piece;
  CastlingRights castling_rights;
  std::optional<Square> en_passant_square;
  unsigned halfmove_clock;
  unsigned fullmove_number;
};

[[nodiscard]] bool IsLegal(const Position& position, Move move);

// A rejected move leaves the position unchanged.
[[nodiscard]] std::optional<UndoState> MakeMove(Position& position, Move move);

// Undo the most recent move first, on the same line of play.
void UnmakeMove(Position& position, const UndoState& undo);

}  // namespace stonewall

#endif  // STONEWALL_SRC_MOVE_PLAY_H_
