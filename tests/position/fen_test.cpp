#include "position/chess_position.hpp"

#include <initializer_list>
#include <iostream>
#include <string_view>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

using stonewall::Colour;
using stonewall::Position;
using stonewall::Square;

int main() {
  const Position start{};
  const auto decoded = Position::FromFen(
      "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
  for (const auto colour : {Colour::kWhite, Colour::kBlack}) {
    if (!decoded ||
        decoded->piece_bitboards(colour) != start.piece_bitboards(colour) ||
        decoded->occupancy(colour) != start.occupancy(colour)) {
      std::cerr << "Wrong starting boards\n";
      return 1;
    }
  }

  const auto sparse = Position::FromFen("r3k3/8/8/8/8/8/8/4K2R w Kq - 12 37");
  if (!sparse || sparse->occupancy(Colour::kWhite) != 0x90 ||
      sparse->occupancy(Colour::kBlack) != (0x11ULL << 56) ||
      sparse->side_to_move != Colour::kWhite ||
      sparse->en_passant_target_square ||
      !sparse->castling_rights.white_kingside ||
      sparse->castling_rights.white_queenside ||
      sparse->castling_rights.black_kingside ||
      !sparse->castling_rights.black_queenside ||
      sparse->halfmove_clock != 12 || sparse->fullmove_number != 37) {
    std::cerr << "Wrong sparse position\n";
    return 1;
  }

  const auto after_e4 = Position::FromFen("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 23");
  if (!after_e4 || after_e4->side_to_move != Colour::kBlack ||
      after_e4->en_passant_target_square != Square::FromAlgebraic("e3") ||
      after_e4->castling_rights.white_kingside ||
      after_e4->castling_rights.white_queenside ||
      after_e4->castling_rights.black_kingside ||
      after_e4->castling_rights.black_queenside) {
    std::cerr << "Wrong en passant position\n";
    return 1;
  }

  const auto after_d5 = Position::FromFen("4k3/8/8/3p4/8/8/8/4K3 w - d6 0 2");
  if (!after_d5 ||
      after_d5->en_passant_target_square != Square::FromAlgebraic("d6")) {
    std::cerr << "Lost en passant target without an adjacent pawn\n";
    return 1;
  }

  for (const std::string_view fen :
       {" 4k3/8/8/8/8/8/8/4K3 w - - 0 1", "4k3/8/8/8/8/8/8/4K3 w - - 0 1 ",
        "4k3/8/8/8/8/8/8/4K3 w  - 0 1", "8/8/8/8/8/8/8/44 w - - 0 1",
        "8/8/8/8/8/8/8/8/8 w - - 0 1", "8/8/8/8/8/8/8/8 w qK - 0 1",
        "8/8/8/8/8/8/8/8 w - - 0 18446744073709551616",
        "8/8/8/8/8/8/8 w - - 0 1", "8/8/8/8/8/8/8/7 w - - 0 1",
        "8/8/8/8/8/8/8/8P w - - 0 1", "8/8/8/8/8/8/8/7x w - - 0 1",
        "8/8/8/8/8/8/8/8 x - - 0 1", "8/8/8/8/8/8/8/8 w KK - 0 1",
        "8/8/8/8/8/8/8/8 w - e3 0 1", "8/8/8/8/8/8/8/8 w - - -1 1",
        "8/8/8/8/8/8/8/8 w - - 0 0", "8/8/8/8/8/8/8/8 w - - 0",
        "8/8/8/8/8/8/8/8 w - - 0 1x", "8/8/8/8/8/8/8/8 w - - 0 1 extra"}) {
    if (Position::FromFen(fen)) {
      std::cerr << "Accepted invalid FEN: " << fen << '\n';
      return 1;
    }
  }
}
