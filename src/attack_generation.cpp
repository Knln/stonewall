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

constexpr bool on_board(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

constexpr Bitboard square_mask(int file, int rank) {
    return Bitboard{1} << (8 * rank + file);
}

consteval std::array<Bitboard, 64> make_attack_table(std::initializer_list<Offset> offsets) {
    std::array<Bitboard, 64> attacks{};
    for (unsigned origin = 0; origin < attacks.size(); ++origin) {
        for (const auto [file_step, rank_step] : offsets) {
            const int file = static_cast<int>(origin % 8) + file_step;
            const int rank = static_cast<int>(origin / 8) + rank_step;
            if (on_board(file, rank)) {
                attacks[origin] |= square_mask(file, rank);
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
        while (on_board(file, rank)) {
            const Bitboard target = square_mask(file, rank);
            attacks |= target;
            if (occupancy & target) {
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

Bitboard Position::attacks_by(Colour colour) const {
    const Bitboard occupied_squares = occupancy();
    const auto& by_piece_type = piece_bitboards(colour);
    Bitboard attacks{};
    for (unsigned piece_type_index = 0; piece_type_index < by_piece_type.size(); ++piece_type_index) {
        const Piece piece{colour, static_cast<PieceType>(piece_type_index)};
        Bitboard origins = by_piece_type[piece_type_index];
        while (origins) {
            const auto origin = static_cast<unsigned>(std::countr_zero(origins));
            attacks |= piece_attacks(piece, origin, occupied_squares);
            origins &= origins - 1;
        }
    }
    return attacks;
}

}
