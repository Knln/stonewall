#include "move_generation.h"

#include <iterator>

namespace stonewall {
namespace {

Bitboard PawnPushes(Square from, bool is_white, Bitboard occupied) {
  const Bitboard single_push = is_white ? from.mask() << 8 : from.mask() >> 8;
  if (single_push & occupied) {
    return 0;
  }

  // A pawn can only skip a square if it could have stopped there.
  if (from.bit_index() / 8 != (is_white ? 1u : 6u)) {
    return single_push;
  }
  const Bitboard double_push = is_white ? single_push << 8 : single_push >> 8;
  return single_push | (double_push & ~occupied);
}

Bitboard CastlingTargets(const Position& position) {
  const bool is_white = position.side_to_move == Colour::white;
  const auto& rights = position.castling_rights;
  const bool has_kingside_right =
      is_white ? rights.white_kingside : rights.black_kingside;
  const bool has_queenside_right =
      is_white ? rights.white_queenside : rights.black_queenside;
  if (!has_kingside_right && !has_queenside_right) {
    return 0;
  }

  const auto& pieces = position.piece_bitboards(position.side_to_move);
  const Bitboard king = pieces[static_cast<unsigned>(PieceType::king)];
  const Bitboard rooks = pieces[static_cast<unsigned>(PieceType::rook)];
  const auto back_rank = [is_white](char file) {
    return Square::from_file_rank(file - 'a', is_white ? 0 : 7)->mask();
  };
  if (!(king & back_rank('e'))) {
    return 0;
  }

  const Bitboard occupied = position.occupancy();
  Bitboard targets = 0;
  if (has_kingside_right && (rooks & back_rank('h')) &&
      !(occupied & (back_rank('f') | back_rank('g')))) {
    targets |= back_rank('g');
  }

  // The king stops on c, but the rook still has to get past b.
  if (has_queenside_right && (rooks & back_rank('a')) &&
      !(occupied & (back_rank('b') | back_rank('c') | back_rank('d')))) {
    targets |= back_rank('c');
  }
  return targets;
}

}  // namespace

void GeneratePseudoLegalMoves(const Position& position,
                              std::vector<Move>& moves) {
  moves.clear();
  const Colour side_to_move = position.side_to_move;
  const bool is_white = side_to_move == Colour::white;
  const Colour opponent = is_white ? Colour::black : Colour::white;
  const auto& enemy_pieces = position.piece_bitboards(opponent);
  const Bitboard enemy_king =
      enemy_pieces[static_cast<unsigned>(PieceType::king)];
  const Bitboard pawns =
      position.piece_bitboards(side_to_move)[
          static_cast<unsigned>(PieceType::pawn)];
  const Bitboard en_passant_target = position.EnPassantTarget();
  const Bitboard capturable_pieces =
      position.occupancy(opponent) & ~enemy_king;
  const Bitboard destinations =
      ~(position.occupancy(side_to_move) | enemy_king);

  Bitboard origins = position.occupancy(side_to_move);
  while (origins) {
    const Square from = PopFirstSquare(origins);
    const Bitboard attacks = position.attacks_from(from);
    const bool is_pawn = (from.mask() & pawns) != 0;
    Bitboard targets = attacks & destinations;
    if (is_pawn) {
      targets = (attacks & (capturable_pieces | en_passant_target)) |
                PawnPushes(from, is_white, position.occupancy());
    }

    while (targets) {
      const Square to = PopFirstSquare(targets);
      if (is_pawn && to.bit_index() / 8 == (is_white ? 7u : 0u)) {
        for (unsigned promotion_index = 0;
             promotion_index < std::size(Move::kPromotionPieces);
             ++promotion_index) {
          moves.push_back(
              Move(from, to, MoveType::kPromotion, promotion_index));
        }
      } else if (is_pawn && (to.mask() & en_passant_target)) {
        moves.push_back(Move(from, to, MoveType::kEnPassant));
      } else {
        moves.push_back(Move(from, to, MoveType::kNormal));
      }
    }
  }

  Bitboard castling_targets = CastlingTargets(position);
  while (castling_targets) {
    const Square king = *Square::from_file_rank(4, is_white ? 0 : 7);
    moves.push_back(
        Move(king, PopFirstSquare(castling_targets), MoveType::kCastling));
  }
}

}  // namespace stonewall
