#include "chess_position.hpp"

#include <array>
#include <bit>
#include <initializer_list>
#include <span>

namespace stonewall {
namespace {

struct Offset {
    int file;
    int rank;
};

consteval std::array<Bitboard, 64> make_attack_table(std::initializer_list<Offset> offsets) {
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

constexpr auto white_pawn_attacks = make_attack_table({{-1, 1}, {1, 1}});
constexpr auto black_pawn_attacks = make_attack_table({{-1, -1}, {1, -1}});
constexpr auto knight_attacks = make_attack_table({
    {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2}, {1, -2}, {1, 2}, {2, -1}, {2, 1}
});
constexpr auto king_attacks = make_attack_table({
    {-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}
});

constexpr Offset bishop_directions[]{{-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
constexpr Offset rook_directions[]{{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

Bitboard sliding_attacks(unsigned origin, Bitboard occupancy, std::span<const Offset> directions) {
    Bitboard attacks{};
    for (const auto [file_step, rank_step] : directions) {
        int file = static_cast<int>(origin % 8) + file_step;
        int rank = static_cast<int>(origin / 8) + rank_step;
        while (const auto target = Square::from_file_rank(file, rank)) {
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

Bitboard piece_attacks(Piece piece, unsigned origin, Bitboard occupancy) {
    switch (piece.type) {
        case PieceType::pawn:
            return piece.colour == Colour::white ? white_pawn_attacks[origin] : black_pawn_attacks[origin];
        case PieceType::knight:
            return knight_attacks[origin];
        case PieceType::bishop:
            return sliding_attacks(origin, occupancy, bishop_directions);
        case PieceType::rook:
            return sliding_attacks(origin, occupancy, rook_directions);
        case PieceType::queen:
            return sliding_attacks(origin, occupancy, bishop_directions) |
                   sliding_attacks(origin, occupancy, rook_directions);
        case PieceType::king:
            return king_attacks[origin];
    }
    return 0;
}

}

Bitboard Position::attacks_from(Square origin) const {
    const auto piece = piece_on(origin);
    return piece ? piece_attacks(*piece, origin.bit_index(), occupancy()) : 0;
}

bool Position::IsSquareAttacked(Square target, Colour attacker) const {
  const auto& by_type = piece_bitboards(attacker);
  const auto pieces = [&by_type](PieceType type) {
    return by_type[static_cast<unsigned>(type)];
  };
  const unsigned index = target.bit_index();

  // Looking back from the target reverses the direction of pawn attacks.
  const Bitboard pawn_origins = attacker == Colour::white
                                    ? black_pawn_attacks[index]
                                    : white_pawn_attacks[index];
  if ((pawn_origins & pieces(PieceType::pawn)) ||
      (knight_attacks[index] & pieces(PieceType::knight)) ||
      (king_attacks[index] & pieces(PieceType::king))) {
    return true;
  }

  const Bitboard queens = pieces(PieceType::queen);
  const Bitboard diagonal = pieces(PieceType::bishop) | queens;
  const Bitboard orthogonal = pieces(PieceType::rook) | queens;
  const Bitboard occupied = occupancy();
  const auto sees_slider = [&](Bitboard sliders, std::span<const Offset> rays) {
    return sliders && (sliding_attacks(index, occupied, rays) & sliders);
  };
  return sees_slider(diagonal, bishop_directions) ||
         sees_slider(orthogonal, rook_directions);
}

Bitboard Position::attacks_by(Colour colour) const {
    const Bitboard occupied_squares = occupancy();
    const auto& by_piece_type = piece_bitboards(colour);
    Bitboard attacks{};
    for (unsigned index = 0; index < by_piece_type.size(); ++index) {
        const Piece piece{colour, static_cast<PieceType>(index)};
        Bitboard origins = by_piece_type[index];
        while (origins) {
            const auto origin = static_cast<unsigned>(std::countr_zero(origins));
            attacks |= piece_attacks(piece, origin, occupied_squares);
            origins &= origins - 1;
        }
    }
    return attacks;
}

}
