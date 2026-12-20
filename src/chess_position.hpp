#pragma once

#include "chess_square.hpp"

#include <array>
#include <optional>
#include <string_view>

namespace stonewall {

enum class Colour { white, black };
enum class PieceType { pawn, knight, bishop, rook, queen, king };
using PieceBitboards = std::array<Bitboard, 6>;

struct Piece {
  Colour colour;
  PieceType type;

  [[nodiscard]] static constexpr std::string_view fen_symbols(
      Colour piece_colour) {
    return piece_colour == Colour::white ? "PNBRQK" : "pnbrqk";
  }

  [[nodiscard]] static constexpr std::optional<Piece> from_fen_symbol(
      char symbol) {
    const auto piece_colour = symbol >= 'a' ? Colour::black : Colour::white;
    const auto type_index = fen_symbols(piece_colour).find(symbol);
    if (type_index == std::string_view::npos) {
      return std::nullopt;
    }
    return Piece{piece_colour, static_cast<PieceType>(type_index)};
  }

  [[nodiscard]] constexpr char fen_symbol() const {
    return fen_symbols(colour)[static_cast<unsigned>(type)];
  }
};

struct CastlingRights {
  bool white_kingside{true};
  bool white_queenside{true};
  bool black_kingside{true};
  bool black_queenside{true};
};

// A position tells us what's on the board now. To know if we've been here
// before, we need the game history as well.
struct Position {
  Colour side_to_move{Colour::white};
  CastlingRights castling_rights{};
  std::optional<Square> en_passant_square{};
  unsigned halfmove_clock{0};
  unsigned fullmove_number{1};

  // We can load a board with just a rook to test its attacks. A valid FEN
  // string doesn't tell us whether we could reach that position in a game.
  [[nodiscard]] static std::optional<Position> decode_fen(std::string_view fen);

  [[nodiscard]] constexpr const PieceBitboards& piece_bitboards(
      Colour colour) const {
    return bitboards_by_colour_[static_cast<unsigned>(colour)].piece_bitboards;
  }

  [[nodiscard]] constexpr Bitboard occupancy(Colour colour) const {
    return bitboards_by_colour_[static_cast<unsigned>(colour)].occupancy;
  }

  [[nodiscard]] constexpr Bitboard occupancy() const {
    return occupancy(Colour::white) | occupancy(Colour::black);
  }

  // A pawn still has to attack this square. The FEN alone doesn't tell us
  // whether the pawn we'd take is actually there.
  [[nodiscard]] Bitboard EnPassantTarget() const {
    if (!en_passant_square) {
      return 0;
    }
    const bool is_white = side_to_move == Colour::white;
    const Square target = *en_passant_square;
    if (target.bit_index() / 8 != (is_white ? 5u : 2u) ||
        (target.mask() & occupancy())) {
      return 0;
    }
    const auto& enemy_pieces =
        piece_bitboards(is_white ? Colour::black : Colour::white);
    const Bitboard enemy_pawns =
        enemy_pieces[static_cast<unsigned>(PieceType::pawn)];
    const Bitboard captured_pawn_mask =
        is_white ? target.mask() >> 8 : target.mask() << 8;
    return (enemy_pawns & captured_pawn_mask) ? target.mask() : 0;
  }

  // A king can't move onto a defended square, even if the defender is pinned.
  [[nodiscard]] Bitboard attacks_from(Square origin) const;
  [[nodiscard]] Bitboard attacks_by(Colour colour) const;
  [[nodiscard]] bool IsSquareAttacked(Square target, Colour attacker) const;

  [[nodiscard]] constexpr std::optional<Piece> piece_on(Square square) const {
    const Bitboard square_mask{square.mask()};
    if (!(occupancy() & square_mask)) {
      return std::nullopt;
    }
    const auto colour = (occupancy(Colour::white) & square_mask)
                            ? Colour::white
                            : Colour::black;
    const auto& by_piece_type = piece_bitboards(colour);
    for (unsigned index = 0; index < by_piece_type.size(); ++index) {
      if (by_piece_type[index] & square_mask) {
        return Piece{colour, static_cast<PieceType>(index)};
      }
    }
    return std::nullopt;
  }

  // Use this to set up the board. Moving a rook here won't change castling
  // rights, the clocks or whose turn it is.
  constexpr void set_piece(Square square, std::optional<Piece> piece) {
    const Bitboard square_mask{square.mask()};
    // A capture can change which side owns the square. Clear the old bit first.
    if (const auto previous_piece = piece_on(square)) {
      auto& bitboards =
          bitboards_by_colour_[static_cast<unsigned>(previous_piece->colour)];
      bitboards.piece_bitboards[static_cast<unsigned>(previous_piece->type)] &=
          ~square_mask;
      bitboards.occupancy &= ~square_mask;
    }
    if (piece) {
      auto& bitboards =
          bitboards_by_colour_[static_cast<unsigned>(piece->colour)];
      bitboards.piece_bitboards[static_cast<unsigned>(piece->type)] |=
          square_mask;
      bitboards.occupancy |= square_mask;
    }
  }

 private:
  // We spend 16 bytes on two extra bitboards so we don't have to OR six
  // piece bitboards together every time we want one side's occupancy.
  struct ColourBitboards {
    PieceBitboards piece_bitboards;
    Bitboard occupancy{};

    constexpr explicit ColourBitboards(PieceBitboards by_piece_type)
        : piece_bitboards{by_piece_type} {
      for (const Bitboard piece_bitboard : piece_bitboards) {
        occupancy |= piece_bitboard;
      }
    }
  };

  // PieceType order. Bit 0 is a1 and bit 63 is h8.
  std::array<ColourBitboards, 2> bitboards_by_colour_{
      ColourBitboards{{0xff00, 0x42, 0x24, 0x81, 0x08, 0x10}},
      ColourBitboards{{0xffULL << 48, 0x42ULL << 56, 0x24ULL << 56,
                       0x81ULL << 56, 0x08ULL << 56, 0x10ULL << 56}}};
};

}  // namespace stonewall
