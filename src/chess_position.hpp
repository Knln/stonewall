#pragma once

#include "chess_square.hpp"

#include <array>
#include <bit>
#include <optional>
#include <string_view>

namespace stonewall {

enum class Colour { white, black };
enum class PieceType { pawn, knight, bishop, rook, queen, king };
using PieceBitboards = std::array<Bitboard, 6>;

constexpr Colour Opposite(Colour colour) {
  return colour == Colour::white ? Colour::black : Colour::white;
}

constexpr Square HomeSquare(Colour colour, char file) {
  const int home_rank = colour == Colour::white ? 1 : 8;
  return Square::from_coordinates(file, home_rank).value();
}

constexpr int PromotionRank(Colour colour) {
  return colour == Colour::white ? 8 : 1;
}

constexpr int EnPassantTargetRank(Colour side_to_move) {
  return side_to_move == Colour::white ? 6 : 3;
}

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

  constexpr bool operator==(const CastlingRights&) const = default;

  // A rook loses its castling right whether it moves or gets taken at home.
  void Revoke(Piece piece, Square square) {
    const bool is_white = piece.colour == Colour::white;
    bool& kingside = is_white ? white_kingside : black_kingside;
    bool& queenside = is_white ? white_queenside : black_queenside;
    if (piece.type == PieceType::king) {
      kingside = false;
      queenside = false;
    } else if (piece.type == PieceType::rook) {
      if (square == HomeSquare(piece.colour, 'h')) {
        kingside = false;
      } else if (square == HomeSquare(piece.colour, 'a')) {
        queenside = false;
      }
    }
  }
};

// A position tells us what's on the board now. To know if we've been here
// before, we need the game history as well.
struct Position {
  Colour side_to_move{Colour::white};
  CastlingRights castling_rights{};
  std::optional<Square> en_passant_square{};
  unsigned halfmove_clock{0};
  unsigned fullmove_number{1};

  constexpr bool operator==(const Position&) const = default;

  [[nodiscard]] std::optional<Square> king_square(Colour colour) const {
    Bitboard kings = pieces(colour, PieceType::king);
    if (!std::has_single_bit(kings)) {
      return std::nullopt;
    }
    return PopFirstSquare(kings);
  }

  // We can load a board with just a rook to test its attacks. A valid FEN
  // string doesn't tell us whether we could reach that position in a game.
  [[nodiscard]] static std::optional<Position> decode_fen(std::string_view fen);

  [[nodiscard]] constexpr const PieceBitboards& piece_bitboards(
      Colour colour) const {
    return bitboards_by_colour_[static_cast<unsigned>(colour)].piece_bitboards;
  }

  [[nodiscard]] constexpr Bitboard pieces(Colour colour, PieceType type) const {
    return piece_bitboards(colour)[static_cast<unsigned>(type)];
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
    if (target.rank() != EnPassantTargetRank(side_to_move) ||
        (target.mask() & occupancy())) {
      return 0;
    }
    const Colour opponent = Opposite(side_to_move);
    const Bitboard enemy_pawns = pieces(opponent, PieceType::pawn);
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

    constexpr bool operator==(const ColourBitboards&) const = default;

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
