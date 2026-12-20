#include "chess_position.hpp"

#include <array>
#include <initializer_list>
#include <span>

namespace stonewall {
namespace {

struct Offset {
  int file;
  int rank;
};

// Nothing can block a pawn, knight or king attack, so we can build these
// tables at compile time. For sliders we need to know what's in the way.
consteval std::array<Bitboard, 64> MakeAttackTable(
    std::initializer_list<Offset> offsets) {
  std::array<Bitboard, 64> attacks{};
  for (unsigned origin = 0; origin < attacks.size(); ++origin) {
    for (const auto [file_step, rank_step] : offsets) {
      const int file = static_cast<int>(origin % 8) + file_step;
      const int rank = static_cast<int>(origin / 8) + rank_step;
      if (const auto target = Square::from_file_rank(file, rank)) {
        attacks[origin] |= target->mask();
      }
    }
  }
  return attacks;
}

constexpr auto kWhitePawnAttacks = MakeAttackTable({{-1, 1}, {1, 1}});
constexpr auto kBlackPawnAttacks = MakeAttackTable({{-1, -1}, {1, -1}});
constexpr auto kKnightAttacks = MakeAttackTable({
  {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2}, {1, -2}, {1, 2}, {2, -1}, {2, 1}
});
constexpr auto kKingAttacks = MakeAttackTable({
  {-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}
});

constexpr Offset kBishopDirections[]{{-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
constexpr Offset kRookDirections[]{{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

Bitboard SlidingAttacks(unsigned origin, Bitboard occupancy,
                        std::span<const Offset> directions) {
  Bitboard attacks{};
  for (const auto [file_step, rank_step] : directions) {
    int file = static_cast<int>(origin % 8) + file_step;
    int rank = static_cast<int>(origin / 8) + rank_step;
    while (const auto target = Square::from_file_rank(file, rank)) {
      // Include the first blocker. If it's ours, we defend that square.
      attacks |= target->mask();
      if (occupancy & target->mask()) {
        break;
      }
      file += file_step;
      rank += rank_step;
    }
  }
  return attacks;
}

Bitboard PieceAttacks(Piece piece, unsigned origin, Bitboard occupancy) {
  switch (piece.type) {
    case PieceType::pawn:
      return piece.colour == Colour::white ? kWhitePawnAttacks[origin]
                                           : kBlackPawnAttacks[origin];
    case PieceType::knight:
      return kKnightAttacks[origin];
    case PieceType::bishop:
      return SlidingAttacks(origin, occupancy, kBishopDirections);
    case PieceType::rook:
      return SlidingAttacks(origin, occupancy, kRookDirections);
    case PieceType::queen:
      return SlidingAttacks(origin, occupancy, kBishopDirections) |
             SlidingAttacks(origin, occupancy, kRookDirections);
    case PieceType::king:
      return kKingAttacks[origin];
  }
  return 0;
}

}  // namespace

Bitboard Position::attacks_from(Square origin) const {
  const auto piece = piece_on(origin);
  return piece ? PieceAttacks(*piece, origin.bit_index(), occupancy()) : 0;
}

bool Position::IsSquareAttacked(Square target, Colour attacker) const {
  // If we only care about the king's square, we can look back from it
  // instead of building the attack map for every enemy piece.
  const auto& by_type = piece_bitboards(attacker);
  const auto pieces = [&by_type](PieceType type) {
    return by_type[static_cast<unsigned>(type)];
  };
  const unsigned index = target.bit_index();

  // Looking back from the target reverses the direction of pawn attacks.
  const Bitboard pawn_origins = attacker == Colour::white
                                   ? kBlackPawnAttacks[index]
                                   : kWhitePawnAttacks[index];
  if ((pawn_origins & pieces(PieceType::pawn)) ||
      (kKnightAttacks[index] & pieces(PieceType::knight)) ||
      (kKingAttacks[index] & pieces(PieceType::king))) {
    return true;
  }

  const Bitboard queens = pieces(PieceType::queen);
  const Bitboard diagonal = pieces(PieceType::bishop) | queens;
  const Bitboard orthogonal = pieces(PieceType::rook) | queens;
  const Bitboard occupied = occupancy();
  const auto sees_slider = [index, occupied](
      Bitboard sliders, std::span<const Offset> rays) {
    return sliders && (SlidingAttacks(index, occupied, rays) & sliders);
  };
  return sees_slider(diagonal, kBishopDirections) ||
         sees_slider(orthogonal, kRookDirections);
}

Bitboard Position::attacks_by(Colour colour) const {
  const Bitboard occupied_squares = occupancy();
  const auto& by_piece_type = piece_bitboards(colour);
  Bitboard attacks{};
  for (unsigned index = 0; index < by_piece_type.size(); ++index) {
    const Piece piece{colour, static_cast<PieceType>(index)};
    Bitboard origins = by_piece_type[index];
    while (origins) {
      const Square origin = PopFirstSquare(origins);
      attacks |= PieceAttacks(piece, origin.bit_index(), occupied_squares);
    }
  }
  return attacks;
}

}  // namespace stonewall
