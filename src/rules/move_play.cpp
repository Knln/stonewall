#include "rules/move_play.hpp"

#include <cstdlib>
#include <limits>
#include <optional>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"
#include "rules/move_generation.hpp"

namespace stonewall {
namespace {

struct CastlingRook {
  Square from;
  Square to;
};

CastlingRook RookMove(Colour colour, Move castle) {
  const bool kingside = castle.to().file() == 'g';
  return {HomeSquare(colour, kingside ? 'h' : 'a'),
          HomeSquare(colour, kingside ? 'f' : 'd')};
}

}  // namespace

void UnmakeMove(Position& position, const UndoState& undo) {
  const Move move = undo.move;
  const Colour colour = undo.moved_piece.colour;
  position.set_piece(move.to(), std::nullopt);
  position.set_piece(move.from(), undo.moved_piece);
  if (undo.captured_piece) {
    position.set_piece(undo.capture_square, undo.captured_piece);
  }
  if (move.type() == MoveType::kCastling) {
    const auto rook = RookMove(colour, move);
    position.set_piece(rook.to, std::nullopt);
    position.set_piece(rook.from, Piece{colour, PieceType::kRook});
  }
  position.side_to_move = colour;
  position.castling_rights = undo.castling_rights;
  position.en_passant_target_square = undo.en_passant_target_square;
  position.halfmove_clock = undo.halfmove_clock;
  position.fullmove_number = undo.fullmove_number;
}

namespace {

Square CaptureSquare(Move move) {
  if (move.type() == MoveType::kEnPassant) {
    return Square::FromCoordinates(move.to().file(), move.from().rank())
        .value();
  }
  return move.to();
}

// FEN accepts the full unsigned range. Don't let a long game reset a clock.
void IncrementMoveCounter(unsigned& counter) {
  if (counter < std::numeric_limits<unsigned>::max()) {
    ++counter;
  }
}

void ApplyMove(Position& position, const UndoState& undo) {
  const Move move = undo.move;
  const Piece piece = undo.moved_piece;
  position.castling_rights.Revoke(piece, move.from());
  if (undo.captured_piece) {
    position.castling_rights.Revoke(*undo.captured_piece, undo.capture_square);
  }

  position.set_piece(move.from(), std::nullopt);
  if (move.type() == MoveType::kEnPassant) {
    position.set_piece(undo.capture_square, std::nullopt);
  } else if (move.type() == MoveType::kCastling) {
    const auto rook = RookMove(piece.colour, move);
    position.set_piece(rook.from, std::nullopt);
    position.set_piece(rook.to, Piece{piece.colour, PieceType::kRook});
  }
  const PieceType piece_type_after_move = move.promotion().value_or(piece.type);
  position.set_piece(move.to(), Piece{piece.colour, piece_type_after_move});

  position.side_to_move = Opposite(piece.colour);
  position.en_passant_target_square.reset();
  if (piece.type == PieceType::kPawn &&
      std::abs(move.to().rank() - move.from().rank()) == 2) {
    position.en_passant_target_square = Square::FromCoordinates(
        move.from().file(), EnPassantTargetRank(position.side_to_move));
  }
  if (piece.type == PieceType::kPawn || undo.captured_piece) {
    position.halfmove_clock = 0;
  } else {
    IncrementMoveCounter(position.halfmove_clock);
  }
  if (piece.colour == Colour::kBlack) {
    IncrementMoveCounter(position.fullmove_number);
  }
}

// The caller has already checked how the pieces move.
std::optional<UndoState> TryPseudoLegalMove(Position& position, Move move) {
  const Colour moving_side = position.side_to_move;
  const Colour opponent = Opposite(moving_side);
  if (move.type() == MoveType::kCastling) {
    // The king crosses the square the rook ends up on. If the king blocks
    // a ray to that square, it's already in check on its starting square.
    const Square transit_square = RookMove(moving_side, move).to;
    if (position.IsSquareAttacked(move.from(), opponent) ||
        position.IsSquareAttacked(transit_square, opponent)) {
      return std::nullopt;
    }
  }

  const Square capture_square = CaptureSquare(move);
  const UndoState undo{
      .move = move,
      .moved_piece = *position.piece_on(move.from()),
      .capture_square = capture_square,
      .captured_piece = position.piece_on(capture_square),
      .castling_rights = position.castling_rights,
      .en_passant_target_square = position.en_passant_target_square,
      .halfmove_clock = position.halfmove_clock,
      .fullmove_number = position.fullmove_number,
  };
  ApplyMove(position, undo);

  // An en passant capture can open a rook's line through both pawns.
  // Check the king once all the pieces are in their new squares.
  if (position.IsSquareAttacked(*position.king_square(moving_side), opponent)) {
    UnmakeMove(position, undo);
    return std::nullopt;
  }
  return undo;
}

bool HasBothKings(const Position& position) {
  return position.king_square(Colour::kWhite) &&
         position.king_square(Colour::kBlack);
}

}  // namespace

std::optional<UndoState> MakeMove(Position& position, Move move) {
  if (!HasBothKings(position) || !IsPseudoLegal(position, move)) {
    return std::nullopt;
  }
  return TryPseudoLegalMove(position, move);
}

bool IsLegal(const Position& position, Move move) {
  Position copy = position;
  return MakeMove(copy, move).has_value();
}

void GenerateLegalMoves(const Position& position, std::vector<Move>& moves) {
  if (!HasBothKings(position)) {
    moves.clear();
    return;
  }
  GeneratePseudoLegalMoves(position, moves);
  Position working = position;
  std::erase_if(moves, [&working](Move move) {
    const auto undo = TryPseudoLegalMove(working, move);
    if (!undo) {
      return true;
    }
    UnmakeMove(working, *undo);
    return false;
  });
}

}  // namespace stonewall
