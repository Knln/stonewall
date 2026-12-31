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
  int middlegame_score = 0;
  int endgame_score = 0;
  int game_phase = 0;

  for (const Colour side : {Colour::kWhite, Colour::kBlack}) {
    const int sign = side == position.side_to_move ? 1 : -1;
    // PeSTO starts at a8. We start at a1, so only White needs a rank flip.
    const unsigned rank_flip = side == Colour::kWhite ? 56u : 0u;
    const auto& by_piece_type = position.piece_bitboards(side);
    for (std::size_t type = 0; type < by_piece_type.size(); ++type) {
      Bitboard squares = by_piece_type[type];
      while (squares) {
        const Square square = PopFirstSquare(squares);
        const unsigned table_index = square.bit_index() ^ rank_flip;
        middlegame_score +=
            sign * (pesto::kMiddlegameValues[type] +
                    pesto::kMiddlegameTables[type][table_index]);
        endgame_score += sign * (pesto::kEndgameValues[type] +
                                 pesto::kEndgameTables[type][table_index]);
        game_phase += pesto::kPhaseWeights[type];
      }
    }
  }

  // Promotions can leave more material on the board than we started with.
  constexpr int kStartingPhase = 24;
  const int middlegame_weight = std::min(game_phase, kStartingPhase);
  const int endgame_weight = kStartingPhase - middlegame_weight;
  return (middlegame_score * middlegame_weight +
          endgame_score * endgame_weight) /
         kStartingPhase;
}

}  // namespace stonewall
