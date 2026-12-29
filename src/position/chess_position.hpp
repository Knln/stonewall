#ifndef STONEWALL_SRC_POSITION_CHESS_POSITION_HPP_
#define STONEWALL_SRC_POSITION_CHESS_POSITION_HPP_

#include <array>
#include <bit>
#include <optional>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

namespace stonewall {

using PieceBitboards = std::array<Bitboard, 6>;

constexpr Square HomeSquare(Colour colour, char file) {
  const int home_rank = colour == Colour::kWhite ? 1 : 8;
  return Square::FromCoordinates(file, home_rank).value();
}

constexpr int PromotionRank(Colour colour) {
  return colour == Colour::kWhite ? 8 : 1;
}

constexpr int EnPassantTargetRank(Colour side_to_move) {
  return side_to_move == Colour::kWhite ? 6 : 3;
}

struct CastlingRights {
  bool white_kingside{true};
  bool white_queenside{true};
  bool black_kingside{true};
  bool black_queenside{true};

  constexpr bool operator==(const CastlingRights&) const = default;

  // Moving or capturing a rook on its starting square revokes that right.
  void Revoke(Piece piece, Square square) {
    const bool is_white = piece.colour == Colour::kWhite;
    bool& kingside = is_white ? white_kingside : black_kingside;
    bool& queenside = is_white ? white_queenside : black_queenside;
    if (piece.type == PieceType::kKing) {
      kingside = false;
      queenside = false;
    } else if (piece.type == PieceType::kRook) {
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
  Colour side_to_move{Colour::kWhite};
  CastlingRights castling_rights{};
  std::optional<Square> en_passant_target_square{};
  unsigned halfmove_clock{0};
  unsigned fullmove_number{1};

  constexpr bool operator==(const Position&) const = default;

  [[nodiscard]] std::optional<Square> king_square(Colour colour) const {
    Bitboard kings = pieces(colour, PieceType::kKing);
    if (!std::has_single_bit(kings)) {
      return std::nullopt;
    }
    return PopFirstSquare(kings);
  }

  // We can load a board with just a rook to test its attacks. A valid FEN
  // string doesn't tell us whether we could reach that position in a game.
  [[nodiscard]] static std::optional<Position> FromFen(std::string_view fen);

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
    return occupancy(Colour::kWhite) | occupancy(Colour::kBlack);
  }

  // The target must be empty with an opponent pawn behind it. Callers still
  // need to check which pawns can reach it and whether taking exposes the king.
  [[nodiscard]] Bitboard EnPassantTarget() const {
    if (!en_passant_target_square) {
      return 0;
    }
    const bool white_to_move = side_to_move == Colour::kWhite;
    const Square target = *en_passant_target_square;
    const Bitboard target_mask = target.mask();
    if (target.rank() != EnPassantTargetRank(side_to_move) ||
        (target_mask & occupancy())) {
      return 0;
    }
    const Colour opponent = Opposite(side_to_move);
    const Bitboard opponent_pawns = pieces(opponent, PieceType::kPawn);
    const Bitboard captured_pawn_mask =
        white_to_move ? target_mask >> 8 : target_mask << 8;
    return (opponent_pawns & captured_pawn_mask) ? target_mask : 0;
  }

  // A king can't move onto a defended square, even if the defender is pinned.
  [[nodiscard]] Bitboard AttacksFrom(Square origin) const;
  [[nodiscard]] Bitboard AttacksBy(Colour colour) const;
  [[nodiscard]] bool IsSquareAttacked(Square target, Colour attacker) const;

  [[nodiscard]] constexpr std::optional<Piece> piece_on(Square square) const {
    const Bitboard square_mask{square.mask()};
    if (!(occupancy() & square_mask)) {
      return std::nullopt;
    }
    const auto colour = (occupancy(Colour::kWhite) & square_mask)
                            ? Colour::kWhite
                            : Colour::kBlack;
    const auto& by_piece_type = piece_bitboards(colour);
    for (unsigned type_index = 0; type_index < by_piece_type.size();
         ++type_index) {
      if (by_piece_type[type_index] & square_mask) {
        return Piece{colour, static_cast<PieceType>(type_index)};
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

  // Start with White on ranks 1 and 2 and Black on ranks 7 and 8, in PieceType
  // order for each side.
  std::array<ColourBitboards, 2> bitboards_by_colour_{
      ColourBitboards{{0xff00, 0x42, 0x24, 0x81, 0x08, 0x10}},
      ColourBitboards{{0xffULL << 48, 0x42ULL << 56, 0x24ULL << 56,
                       0x81ULL << 56, 0x08ULL << 56, 0x10ULL << 56}}};
};

}  // namespace stonewall

#endif  // STONEWALL_SRC_POSITION_CHESS_POSITION_HPP_
