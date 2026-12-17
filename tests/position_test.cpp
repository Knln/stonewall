#include "chess_position.hpp"

#include <bit>
#include <iostream>
#include <string>
#include <string_view>

using namespace stonewall;

int main() {
    const Position start{};
    constexpr std::string_view expected{
        "RNBQKBNRPPPPPPPP"
        "................"
        "................"
        "pppppppprnbqkbnr"
    };
    for (unsigned i = 0; i < expected.size(); ++i) {
        const std::string name{static_cast<char>('a' + i % 8), static_cast<char>('1' + i / 8)};
        const auto square = Square::from_algebraic(name);
        const auto piece = square ? start.piece_on(*square) : std::nullopt;
        if (!square || (piece ? piece->fen_symbol() : '.') != expected[i]) {
            std::cerr << "Wrong starting square " << name << '\n';
            return 1;
        }
    }

    for (const auto colour : {Colour::white, Colour::black}) {
        int count = 0;
        for (const Bitboard board : start.piece_bitboards(colour)) {
            count += std::popcount(board);
        }
        if (count != 16) {
            std::cerr << "Expected 16 pieces per side\n";
            return 1;
        }
    }

    if (start.occupancy(Colour::white) != 0xffff || start.occupancy(Colour::black) != 0xffffULL << 48 ||
        start.occupancy() != 0xffff00000000ffffULL) {
        std::cerr << "Wrong starting occupancy\n";
        return 1;
    }

    const auto& rights = start.castling_rights;
    if (start.side_to_move != Colour::white || !rights.white_kingside || !rights.white_queenside ||
        !rights.black_kingside || !rights.black_queenside || start.en_passant_square ||
        start.halfmove_clock != 0 || start.fullmove_number != 1) {
        std::cerr << "Wrong starting position metadata\n";
        return 1;
    }

    auto copy = start;
    const auto a2 = *Square::from_algebraic("a2");
    const Bitboard mask{Bitboard{1} << a2.bit_index()};
    copy.set_piece(a2, std::nullopt);
    copy.side_to_move = Colour::black;
    if (copy.piece_on(a2) || !start.piece_on(a2) || start.side_to_move != Colour::white ||
        copy.occupancy() != (start.occupancy() & ~mask) ||
        (copy.piece_bitboards(Colour::white)[static_cast<unsigned>(PieceType::pawn)] & mask)) {
        std::cerr << "Position copy did not isolate changes\n";
        return 1;
    }

    copy.set_piece(a2, Piece{Colour::black, PieceType::rook});
    if (copy.occupancy(Colour::black) != (start.occupancy(Colour::black) | mask) ||
        !copy.piece_on(a2) || copy.piece_on(a2)->fen_symbol() != 'r') {
        std::cerr << "Wrong occupancy after placing a black rook\n";
        return 1;
    }

    copy.set_piece(a2, Piece{Colour::white, PieceType::pawn});
    for (const auto colour : {Colour::white, Colour::black}) {
        if (copy.occupancy(colour) != start.occupancy(colour) ||
            copy.piece_bitboards(colour) != start.piece_bitboards(colour)) {
            std::cerr << "Replacing the rook did not restore the starting boards\n";
            return 1;
        }
    }
}
