#pragma once

#include "square.hpp"

#include <array>
#include <cstdint>
#include <optional>

namespace stonewall {

using Bitboard = std::uint64_t;
enum class Colour { white, black };
enum class PieceType { pawn, knight, bishop, rook, queen, king };

struct Piece {
    Colour colour;
    PieceType type;

    [[nodiscard]] constexpr char symbol() const {
        return (colour == Colour::white ? "PNBRQK" : "pnbrqk")[static_cast<unsigned>(type)];
    }
};

struct CastlingRights {
    bool white_kingside{true};
    bool white_queenside{true};
    bool black_kingside{true};
    bool black_queenside{true};
};

struct Position {
    // PieceType order. Bit 0 is a1 and bit 63 is h8.
    std::array<Bitboard, 6> white{0xff00, 0x42, 0x24, 0x81, 0x08, 0x10};
    std::array<Bitboard, 6> black{
        0xffULL << 48, 0x42ULL << 56, 0x24ULL << 56,
        0x81ULL << 56, 0x08ULL << 56, 0x10ULL << 56
    };
    Colour side_to_move{Colour::white};
    CastlingRights castling{};
    std::optional<Square> en_passant{};
    unsigned halfmove_clock{0};
    unsigned fullmove_number{1};

    [[nodiscard]] constexpr std::optional<Piece> at(Square square) const {
        const Bitboard mask{Bitboard{1} << square.index()};
        for (unsigned i = 0; i < white.size(); ++i) {
            const auto type = static_cast<PieceType>(i);
            if (white[i] & mask) {
                return Piece{Colour::white, type};
            }
            if (black[i] & mask) {
                return Piece{Colour::black, type};
            }
        }
        return std::nullopt;
    }
};

} // namespace stonewall
