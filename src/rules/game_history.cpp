#include "rules/game_history.hpp"

#include <algorithm>
#include <cassert>

#include "position/chess_piece.hpp"
#include "rules/dead_position.hpp"
#include "rules/move_generation.hpp"
#include "rules/move_play.hpp"

namespace stonewall {
namespace {

constexpr unsigned kFiftyMoveClaimHalfmoves = 100;
constexpr unsigned kSeventyFiveMoveDrawHalfmoves = 150;

Position SnapshotForRepetition(const Position& position) {
  Position snapshot = position;
  snapshot.halfmove_clock = 0;
  snapshot.fullmove_number = 1;
  if (snapshot.EnPassantTarget()) {
    std::vector<Move> candidates;
    GeneratePseudoLegalMoves(position, candidates);
    // En passant only changes the position for repetition if we can play it.
    if (std::ranges::any_of(candidates, [&position](Move move) {
          return move.type() == MoveType::kEnPassant && IsLegal(position, move);
        })) {
      return snapshot;
    }
  }
  snapshot.en_passant_target_square.reset();
  return snapshot;
}

}  // namespace

bool InCheck(const Position& position) {
  const Colour side_to_move = position.side_to_move;
  const auto king_square = position.king_square(side_to_move);
  return king_square &&
         position.IsSquareAttacked(*king_square, Opposite(side_to_move));
}

GameHistory::GameHistory(const Position& initial_position) {
  Push(initial_position);
}

void GameHistory::Push(const Position& position) {
  repetition_positions_.push_back(SnapshotForRepetition(position));
}

void GameHistory::Pop() {
  assert(repetition_positions_.size() > 1);
  repetition_positions_.pop_back();
}

std::size_t GameHistory::Repetitions(const Position& snapshot,
                                     std::size_t positions_to_check) const {
  const auto positions = std::span{repetition_positions_};
  const auto recent_positions =
      positions.last(std::min(positions.size(), positions_to_check));
  return static_cast<std::size_t>(
      std::ranges::count(recent_positions, snapshot));
}

std::size_t GameHistory::CurrentRepetitions(const Position& position) const {
  return Repetitions(repetition_positions_.back(),
                     std::size_t{position.halfmove_clock} + 1);
}

bool GameHistory::CanReachThreefold(const Position& position) const {
  // To repeat twice, both players must move away and back twice.
  return repetition_positions_.size() >= 8 && position.halfmove_clock >= 7;
}

bool GameHistory::CanConfirmPlayWithoutClaim(const Position& position) const {
  // A claim by intended move can come a ply before a claim on the board.
  if (position.halfmove_clock >= kFiftyMoveClaimHalfmoves - 1 ||
      CanReachThreefold(position) || CurrentRepetitions(position) >= 3) {
    return false;
  }

  // Even a forced capture leaves our own rook or queen on the board.
  // With neither, we need the full dead position check.
  const Colour side = position.side_to_move;
  if (!position.pieces(side, PieceType::kRook) &&
      !position.pieces(side, PieceType::kQueen)) {
    return false;
  }

  return HasLegalMove(position);
}

GameOutcome GameHistory::Outcome(const Position& position,
                                 std::span<const Move> legal_moves) const {
  if (legal_moves.empty()) {
    return InCheck(position) ? GameOutcome::kCheckmate
                             : GameOutcome::kStalemate;
  }
  if (IsDeadPosition(position, legal_moves)) {
    return GameOutcome::kDeadPosition;
  }
  if (CurrentRepetitions(position) >= 5) {
    return GameOutcome::kFivefoldRepetition;
  }
  if (position.halfmove_clock >= kSeventyFiveMoveDrawHalfmoves) {
    return GameOutcome::kSeventyFiveMove;
  }
  return GameOutcome::kOngoing;
}

std::optional<DrawClaim> GameHistory::Claim(
    Position& position, std::span<const Move> legal_moves) const {
  if (CurrentRepetitions(position) >= 3) {
    return DrawClaim{GameOutcome::kThreefoldRepetition, std::nullopt};
  }
  if (position.halfmove_clock >= kFiftyMoveClaimHalfmoves) {
    return DrawClaim{GameOutcome::kFiftyMove, std::nullopt};
  }

  const bool can_reach_threefold = CanReachThreefold(position);
  if (!can_reach_threefold &&
      position.halfmove_clock < kFiftyMoveClaimHalfmoves - 1) {
    return std::nullopt;
  }
  for (const Move move : legal_moves) {
    const UndoState undo = MakeMove(position, move).value();
    const bool can_claim_fifty_moves =
        position.halfmove_clock >= kFiftyMoveClaimHalfmoves;
    const bool reaches_threefold = can_reach_threefold &&
                                   position.halfmove_clock != 0 &&
                                   Repetitions(SnapshotForRepetition(position),
                                               position.halfmove_clock) >= 2;
    UnmakeMove(position, undo);
    if (reaches_threefold) {
      return DrawClaim{GameOutcome::kThreefoldRepetition, move};
    }
    if (can_claim_fifty_moves) {
      return DrawClaim{GameOutcome::kFiftyMove, move};
    }
  }
  return std::nullopt;
}

}  // namespace stonewall
