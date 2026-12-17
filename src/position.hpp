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
    Colour side_to_move{Colour::white};
    CastlingRights castling{};
    std::optional<Square> en_passant{};
    unsigned halfmove_clock{0};
    unsigned fullmove_number{1};

    [[nodiscard]] constexpr const std::array<Bitboard, 6>& pieces(Colour colour) const {
        return sides_[static_cast<unsigned>(colour)].pieces;
    }

    [[nodiscard]] constexpr Bitboard occupied(Colour colour) const {
        return sides_[static_cast<unsigned>(colour)].occupied;
    }

    [[nodiscard]] constexpr Bitboard occupied() const {
        return occupied(Colour::white) | occupied(Colour::black);
    }

    [[nodiscard]] constexpr std::optional<Piece> at(Square square) const {
        const Bitboard mask{Bitboard{1} << square.index()};
        if (!(occupied() & mask)) {
            return std::nullopt;
        }
        const auto colour = (occupied(Colour::white) & mask) ? Colour::white : Colour::black;
        const auto& boards = pieces(colour);
        for (unsigned i = 0; i < boards.size(); ++i) {
            if (boards[i] & mask) {
                return Piece{colour, static_cast<PieceType>(i)};
            }
        }
        return std::nullopt;
    }

    constexpr void set_piece(Square square, std::optional<Piece> piece) {
        const Bitboard mask{Bitboard{1} << square.index()};
        if (const auto previous = at(square)) {
            auto& side = sides_[static_cast<unsigned>(previous->colour)];
            side.pieces[static_cast<unsigned>(previous->type)] &= ~mask;
            side.occupied &= ~mask;
        }
        if (piece) {
            auto& side = sides_[static_cast<unsigned>(piece->colour)];
            side.pieces[static_cast<unsigned>(piece->type)] |= mask;
            side.occupied |= mask;
        }
    }

private:
    struct Side {
        std::array<Bitboard, 6> pieces;
        Bitboard occupied{};

        constexpr explicit Side(std::array<Bitboard, 6> boards) : pieces{boards} {
            for (const Bitboard board : pieces) {
                occupied |= board;
            }
        }
    };

    // PieceType order. Bit 0 is a1 and bit 63 is h8.
    std::array<Side, 2> sides_{
        Side{{0xff00, 0x42, 0x24, 0x81, 0x08, 0x10}},
        Side{{0xffULL << 48, 0x42ULL << 56, 0x24ULL << 56,
              0x81ULL << 56, 0x08ULL << 56, 0x10ULL << 56}}
    };
};

} // namespace stonewall
