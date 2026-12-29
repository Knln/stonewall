#include "evaluation/evaluation.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include "evaluation/pesto_tables.hpp"
#include "position/chess_piece.hpp"
#include "position/chess_position.hpp"
#include "position/chess_square.hpp"

namespace stonewall {

int Evaluate(const Position& position) {
  int middlegame = 0;
  int endgame = 0;
  int phase = 0;
  for (const Colour side : {Colour::kWhite, Colour::kBlack}) {
    const int sign = side == position.side_to_move ? 1 : -1;
    const auto& pieces = position.piece_bitboards(side);
    for (std::size_t type = 0; type < pieces.size(); ++type) {
      Bitboard squares = pieces[type];
      while (squares) {
        const Square square = PopFirstSquare(squares);
        // PeSTO starts at a8. We start at a1, so only White needs a rank flip.
        const unsigned index = side == Colour::kWhite ? square.bit_index() ^ 56u
                                                      : square.bit_index();
        middlegame += sign * (pesto::kMiddlegameValues[type] +
                              pesto::kMiddlegameTables[type][index]);
        endgame += sign * (pesto::kEndgameValues[type] +
                           pesto::kEndgameTables[type][index]);
        phase += pesto::kPhaseWeights[type];
      }
    }
  }

  // Promotions can leave more material on the board than we started with.
  constexpr int kStartingPhase = 24;
  phase = std::min(phase, kStartingPhase);
  return (middlegame * phase + endgame * (kStartingPhase - phase)) /
         kStartingPhase;
}

}  // namespace stonewall
