#ifndef STONEWALL_SRC_RULES_MOVE_PLAY_HPP_
#define STONEWALL_SRC_RULES_MOVE_PLAY_HPP_

#include <optional>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"

namespace stonewall {

// Keep one record per move. We can't work out the old castling rights or
// the previous en passant target by looking at the board after the move.
struct UndoState {
  Move move;
  Piece moved_piece;
  // En passant takes the pawn beside the mover's starting square.
  Square capture_square;
  std::optional<Piece> captured_piece;
  CastlingRights castling_rights;
  std::optional<Square> en_passant_target_square;
  unsigned halfmove_clock;
  unsigned fullmove_number;
};

[[nodiscard]] bool IsLegal(const Position& position, Move move);

// A rejected move leaves the position unchanged.
[[nodiscard]] std::optional<UndoState> MakeMove(Position& position, Move move);

// Undo the most recent move first, on the same line of play.
void UnmakeMove(Position& position, const UndoState& undo);

}  // namespace stonewall

#endif  // STONEWALL_SRC_RULES_MOVE_PLAY_HPP_
