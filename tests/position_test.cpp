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

    for (const auto& boards : {start.white, start.black}) {
        int count = 0;
        for (const Bitboard board : boards) {
            count += std::popcount(board);
        }
        if (count != 16) {
            std::cerr << "Expected 16 pieces per side\n";
            return 1;
        }
    }

    const auto& rights = start.castling;
    if (start.side_to_move != Colour::white || !rights.white_kingside || !rights.white_queenside ||
        !rights.black_kingside || !rights.black_queenside || start.en_passant ||
        start.halfmove_clock != 0 || start.fullmove_number != 1) {
        std::cerr << "Wrong starting position metadata\n";
        return 1;
    }

    auto copy = start;
    copy.white[static_cast<unsigned>(PieceType::pawn)] = 0;
    copy.side_to_move = Colour::black;
    const auto a2 = *Square::parse("a2");
    if (copy.at(a2) || !start.at(a2) || start.side_to_move != Colour::white) {
        std::cerr << "Position copy did not isolate changes\n";
        return 1;
    }
}
