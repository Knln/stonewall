#include "position/chess_position.hpp"

#include <bit>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

using stonewall::Bitboard;
using stonewall::Colour;
using stonewall::Piece;
using stonewall::PieceType;
using stonewall::Position;
using stonewall::Square;

int main() {
  const Position start{};
  constexpr std::string_view kStartingPieces{
      "RNBQKBNRPPPPPPPP"
      "................"
      "................"
      "pppppppprnbqkbnr"};
  for (unsigned square_index = 0; square_index < kStartingPieces.size();
       ++square_index) {
    const std::string coordinate{static_cast<char>('a' + square_index % 8),
                                 static_cast<char>('1' + square_index / 8)};
    const auto square = Square::FromAlgebraic(coordinate);
    const auto piece = square ? start.piece_on(*square) : std::nullopt;
    if (!square ||
        (piece ? piece->fen_symbol() : '.') != kStartingPieces[square_index]) {
      std::cerr << "Wrong starting square " << coordinate << '\n';
      return 1;
    }
  }

  for (const auto colour : {Colour::kWhite, Colour::kBlack}) {
    int piece_count = 0;
    for (const Bitboard piece_mask : start.piece_bitboards(colour)) {
      piece_count += std::popcount(piece_mask);
    }
    if (piece_count != 16) {
      std::cerr << "Expected 16 pieces per side\n";
      return 1;
    }
  }

  if (start.occupancy(Colour::kWhite) != 0xffff ||
      start.occupancy(Colour::kBlack) != 0xffffULL << 48 ||
      start.occupancy() != 0xffff00000000ffffULL) {
    std::cerr << "Wrong starting occupancy\n";
    return 1;
  }

  const auto& rights = start.castling_rights;
  if (start.side_to_move != Colour::kWhite || !rights.white_kingside ||
      !rights.white_queenside || !rights.black_kingside ||
      !rights.black_queenside || start.en_passant_target_square ||
      start.halfmove_clock != 0 || start.fullmove_number != 1) {
    std::cerr << "Wrong starting position metadata\n";
    return 1;
  }

  auto copy = start;
  const auto a2 = *Square::FromAlgebraic("a2");
  const Bitboard a2_mask = a2.mask();
  copy.set_piece(a2, std::nullopt);
  copy.side_to_move = Colour::kBlack;
  if (copy.piece_on(a2) || !start.piece_on(a2) ||
      start.side_to_move != Colour::kWhite ||
      copy.occupancy() != (start.occupancy() & ~a2_mask) ||
      (copy.pieces(Colour::kWhite, PieceType::kPawn) & a2_mask)) {
    std::cerr << "Position copy did not isolate changes\n";
    return 1;
  }

  copy.set_piece(a2, Piece{Colour::kBlack, PieceType::kRook});
  if (copy.occupancy(Colour::kBlack) !=
          (start.occupancy(Colour::kBlack) | a2_mask) ||
      !copy.piece_on(a2) || copy.piece_on(a2)->fen_symbol() != 'r') {
    std::cerr << "Wrong occupancy after placing a black rook\n";
    return 1;
  }

  copy.set_piece(a2, Piece{Colour::kWhite, PieceType::kPawn});
  for (const auto colour : {Colour::kWhite, Colour::kBlack}) {
    if (copy.occupancy(colour) != start.occupancy(colour) ||
        copy.piece_bitboards(colour) != start.piece_bitboards(colour)) {
      std::cerr << "Replacing the rook did not restore the starting boards\n";
      return 1;
    }
  }
}
