#include "position.hpp"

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
        const auto square = Square::parse(name);
        const auto piece = square ? start.at(*square) : std::nullopt;
        if (!square || (piece ? piece->symbol() : '.') != expected[i]) {
            std::cerr << "Wrong starting square " << name << '\n';
            return 1;
        }
    }

    for (const auto colour : {Colour::white, Colour::black}) {
        int count = 0;
        for (const Bitboard board : start.pieces(colour)) {
            count += std::popcount(board);
        }
        if (count != 16) {
            std::cerr << "Expected 16 pieces per side\n";
            return 1;
        }
    }

    if (start.occupied(Colour::white) != 0xffff || start.occupied(Colour::black) != 0xffffULL << 48 ||
        start.occupied() != 0xffff00000000ffffULL) {
        std::cerr << "Wrong starting occupancy\n";
        return 1;
    }

    const auto& rights = start.castling;
    if (start.side_to_move != Colour::white || !rights.white_kingside || !rights.white_queenside ||
        !rights.black_kingside || !rights.black_queenside || start.en_passant ||
        start.halfmove_clock != 0 || start.fullmove_number != 1) {
        std::cerr << "Wrong starting position metadata\n";
        return 1;
    }

    auto copy = start;
    const auto a2 = *Square::parse("a2");
    const Bitboard mask{Bitboard{1} << a2.index()};
    copy.set_piece(a2, std::nullopt);
    copy.side_to_move = Colour::black;
    if (copy.at(a2) || !start.at(a2) || start.side_to_move != Colour::white ||
        copy.occupied() != (start.occupied() & ~mask) ||
        (copy.pieces(Colour::white)[static_cast<unsigned>(PieceType::pawn)] & mask)) {
        std::cerr << "Position copy did not isolate changes\n";
        return 1;
    }

    copy.set_piece(a2, Piece{Colour::black, PieceType::rook});
    if (copy.occupied(Colour::black) != (start.occupied(Colour::black) | mask) ||
        !copy.at(a2) || copy.at(a2)->symbol() != 'r') {
        std::cerr << "Wrong occupancy after placing a black rook\n";
        return 1;
    }

    copy.set_piece(a2, Piece{Colour::white, PieceType::pawn});
    for (const auto colour : {Colour::white, Colour::black}) {
        if (copy.occupied(colour) != start.occupied(colour) || copy.pieces(colour) != start.pieces(colour)) {
            std::cerr << "Replacing the rook did not restore the starting boards\n";
            return 1;
        }
    }
}
