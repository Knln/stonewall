#include "rules/move_generation.hpp"

#include <iterator>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"
#include "rules/move_play.hpp"

namespace stonewall {
namespace {

Bitboard PawnPushes(Square from, Colour side_to_move, Bitboard occupied) {
  const bool is_white = side_to_move == Colour::kWhite;
  const Bitboard single_push = is_white ? from.mask() << 8 : from.mask() >> 8;
  if (single_push & occupied) {
    return 0;
  }

  // A pawn can only skip a square if it could have stopped there.
  const int starting_rank = is_white ? 2 : 7;
  if (from.rank() != starting_rank) {
    return single_push;
  }
  const Bitboard double_push = is_white ? single_push << 8 : single_push >> 8;
  return single_push | (double_push & ~occupied);
}

Bitboard CastlingTargets(const Position& position) {
  const Colour side_to_move = position.side_to_move;
  const bool is_white = side_to_move == Colour::kWhite;
  const auto& rights = position.castling_rights;
  const bool has_kingside_right =
      is_white ? rights.white_kingside : rights.black_kingside;
  const bool has_queenside_right =
      is_white ? rights.white_queenside : rights.black_queenside;
  if (!has_kingside_right && !has_queenside_right) {
    return 0;
  }

  const Bitboard king = position.pieces(side_to_move, PieceType::kKing);
  const Bitboard rooks = position.pieces(side_to_move, PieceType::kRook);
  const auto home_square_mask = [side_to_move](char file) {
    return HomeSquare(side_to_move, file).mask();
  };
  if (!(king & home_square_mask('e'))) {
    return 0;
  }

  const Bitboard occupied = position.occupancy();
  const Bitboard kingside_path = home_square_mask('f') | home_square_mask('g');
  // The king stops on c, but the rook still has to get past b.
  const Bitboard queenside_path =
      home_square_mask('b') | home_square_mask('c') | home_square_mask('d');

  Bitboard targets = 0;
  if (has_kingside_right && (rooks & home_square_mask('h')) &&
      !(occupied & kingside_path)) {
    targets |= home_square_mask('g');
  }
  if (has_queenside_right && (rooks & home_square_mask('a')) &&
      !(occupied & queenside_path)) {
    targets |= home_square_mask('c');
  }
  return targets;
}

// Checking one move and generating all moves must agree on the target squares.
class MoveTargets {
 public:
  explicit MoveTargets(const Position& position) : position_(position) {}

  Bitboard From(Square from) const {
    const Bitboard attacks = position_.AttacksFrom(from);
    if (!(pawns_ & from.mask())) {
      return attacks & non_pawn_targets_;
    }
    const Bitboard captures = attacks & pawn_capture_targets_;
    const Bitboard pushes =
        PawnPushes(from, side_to_move_, position_.occupancy());
    return captures | pushes;
  }

  MoveType Type(Square from, Square to) const {
    if (!(pawns_ & from.mask())) {
      return MoveType::kNormal;
    }
    if (to.rank() == PromotionRank(side_to_move_)) {
      return MoveType::kPromotion;
    }
    return (to.mask() & en_passant_target_) ? MoveType::kEnPassant
                                            : MoveType::kNormal;
  }

 private:
  const Position& position_;
  const Colour side_to_move_ = position_.side_to_move;
  const Colour opponent_ = Opposite(side_to_move_);
  const Bitboard pawns_ = position_.pieces(side_to_move_, PieceType::kPawn);
  const Bitboard opponent_king_ = position_.pieces(opponent_, PieceType::kKing);
  const Bitboard non_pawn_targets_ =
      ~(position_.occupancy(side_to_move_) | opponent_king_);
  const Bitboard en_passant_target_ = position_.EnPassantTarget();
  // En passant is the only capture that lands on an empty square.
  const Bitboard pawn_capture_targets_ =
      (position_.occupancy(opponent_) & ~opponent_king_) | en_passant_target_;
};

}  // namespace

void Move::AppendCandidates(Square from, Square to, MoveType type,
                            std::vector<Move>& moves) {
  if (type != MoveType::kPromotion) {
    moves.push_back(Move(from, to, type));
    return;
  }
  for (unsigned promotion_index = 0;
       promotion_index < std::size(kPromotionPieces); ++promotion_index) {
    moves.push_back(Move(from, to, type, promotion_index));
  }
}

bool IsPseudoLegal(const Position& position, Move move) {
  const auto piece = position.piece_on(move.from());
  if (!piece || piece->colour != position.side_to_move) {
    return false;
  }
  if (move.type() == MoveType::kCastling) {
    return piece->type == PieceType::kKing &&
           move.from() == HomeSquare(piece->colour, 'e') &&
           (CastlingTargets(position) & move.to().mask());
  }

  const MoveTargets targets(position);
  return (targets.From(move.from()) & move.to().mask()) &&
         move.type() == targets.Type(move.from(), move.to());
}

namespace {

// Stop as soon as the caller has the reply it needs.
template <typename Visitor>
bool VisitMoveTargets(const Position& position, Visitor visit) {
  const Colour side_to_move = position.side_to_move;
  const MoveTargets targets(position);
  Bitboard origins = position.occupancy(side_to_move);
  while (origins) {
    const Square from = PopFirstSquare(origins);
    Bitboard destinations = targets.From(from);
    while (destinations) {
      const Square to = PopFirstSquare(destinations);
      if (visit(from, to, targets.Type(from, to))) {
        return true;
      }
    }
  }

  Bitboard castling_targets = CastlingTargets(position);
  while (castling_targets) {
    const Square king_from = HomeSquare(side_to_move, 'e');
    const Square to = PopFirstSquare(castling_targets);
    if (visit(king_from, to, MoveType::kCastling)) {
      return true;
    }
  }
  return false;
}

}  // namespace

void GeneratePseudoLegalMoves(const Position& position,
                              std::vector<Move>& moves) {
  moves.clear();
  VisitMoveTargets(position, [&moves](Square from, Square to, MoveType type) {
    Move::AppendCandidates(from, to, type, moves);
    return false;
  });
}

bool HasLegalMove(const Position& position) {
  const auto legal_reply = [&position](Square from, Square to, MoveType type) {
    // The promotion piece makes no difference to our own king's safety.
    return IsLegal(position, Move(from, to, type));
  };
  return VisitMoveTargets(position, legal_reply);
}

}  // namespace stonewall
