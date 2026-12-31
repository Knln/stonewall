#include "rules/dead_position.hpp"

#include <algorithm>
#include <bit>
#include <initializer_list>
#include <optional>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"
#include "rules/move_play.hpp"

namespace stonewall {
namespace {

bool HasInsufficientMaterial(const Position& position) {
  const Bitboard kings = position.pieces(Colour::kWhite, PieceType::kKing) |
                         position.pieces(Colour::kBlack, PieceType::kKing);
  const Bitboard non_king_pieces = position.occupancy() & ~kings;
  const Bitboard knights = position.pieces(Colour::kWhite, PieceType::kKnight) |
                           position.pieces(Colour::kBlack, PieceType::kKnight);
  const Bitboard bishops = position.pieces(Colour::kWhite, PieceType::kBishop) |
                           position.pieces(Colour::kBlack, PieceType::kBishop);
  if (non_king_pieces & ~(knights | bishops)) {
    return false;
  }
  if (std::popcount(non_king_pieces) <= 1) {
    return true;
  }

  // With only same-colour bishops, neither side can cover both square colours.
  constexpr Bitboard kDarkSquares = 0xAA55AA55AA55AA55ULL;
  return !knights && (!(bishops & kDarkSquares) || !(bishops & ~kDarkSquares));
}

// Give each king every route it could take if the other king stepped aside.
// If neither can reach a capture even then, the pawn wall stays put.
bool CanKingTakePawn(Position board, Colour side) {
  const Colour opponent = Opposite(side);
  const Bitboard target_pawns = board.pieces(opponent, PieceType::kPawn);
  Bitboard frontier = board.pieces(side, PieceType::kKing);
  board.set_piece(*board.king_square(opponent), std::nullopt);
  board.set_piece(*board.king_square(side), std::nullopt);
  Bitboard blocked = board.AttacksBy(opponent) |
                     board.pieces(side, PieceType::kPawn) | frontier;
  while (frontier) {
    const Square from = PopFirstSquare(frontier);
    board.set_piece(from, Piece{side, PieceType::kKing});
    const Bitboard reachable = board.AttacksFrom(from) & ~blocked;
    board.set_piece(from, std::nullopt);
    if (reachable & target_pawns) {
      return true;
    }
    blocked |= reachable;
    frontier |= reachable;
  }
  return false;
}

bool HasLockedPawns(const Position& position,
                    std::span<const Move> legal_moves) {
  const Bitboard white_pawns =
      position.pieces(Colour::kWhite, PieceType::kPawn);
  const Bitboard black_pawns =
      position.pieces(Colour::kBlack, PieceType::kPawn);
  const Bitboard pawns = white_pawns | black_pawns;
  if (!pawns || std::popcount(position.occupancy() & ~pawns) != 2) {
    return false;
  }
  // A king blocking a push can move away. Only count pawns as blockers.
  if (((white_pawns << 8) | (black_pawns >> 8)) & ~pawns) {
    return false;
  }
  // FEN records a double push even when nobody can take en passant.
  if (std::ranges::any_of(legal_moves, [](Move move) {
        return move.type() == MoveType::kEnPassant;
      })) {
    return false;
  }
  for (const Colour side : {Colour::kWhite, Colour::kBlack}) {
    Bitboard origins = position.pieces(side, PieceType::kPawn);
    while (origins) {
      if (position.AttacksFrom(PopFirstSquare(origins)) &
          position.occupancy(Opposite(side))) {
        return false;
      }
    }
  }
  return !CanKingTakePawn(position, Colour::kWhite) &&
         !CanKingTakePawn(position, Colour::kBlack);
}

}  // namespace

bool IsDeadPosition(const Position& position,
                    std::span<const Move> legal_moves) {
  if (legal_moves.empty()) {
    return false;
  }
  if (HasInsufficientMaterial(position) ||
      HasLockedPawns(position, legal_moves)) {
    return true;
  }
  // If every reply is a capture, check what we have left after each one.
  for (const Move move : legal_moves) {
    if (!position.piece_on(move.to())) {
      return false;
    }
    Position next = position;
    if (!MakeMove(next, move)) {
      return false;
    }
    // After a capture there is no en passant reply to check.
    if (!HasInsufficientMaterial(next) && !HasLockedPawns(next, {})) {
      return false;
    }
  }
  return true;
}

}  // namespace stonewall
