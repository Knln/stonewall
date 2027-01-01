#ifndef STONEWALL_SRC_RULES_GAME_HISTORY_HPP_
#define STONEWALL_SRC_RULES_GAME_HISTORY_HPP_

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "position/chess_move.hpp"
#include "position/chess_position.hpp"

namespace stonewall {

enum class GameOutcome {
  kOngoing,
  kCheckmate,
  kStalemate,
  kDeadPosition,
  kFivefoldRepetition,
  kSeventyFiveMove,
  kThreefoldRepetition,
  kFiftyMove,
};

struct DrawClaim {
  GameOutcome reason;
  // Announce this move to claim the draw without playing it.
  std::optional<Move> intended_move;
};

[[nodiscard]] bool InCheck(const Position& position);

// Keep the last entry in step with the current position.
class GameHistory {
 public:
  explicit GameHistory(const Position& initial_position);
  // Record the position after making a move. Pop that entry when undoing it.
  void Push(const Position& position);
  void Pop();

  // A false result means we still need to check the full set of replies.
  [[nodiscard]] bool CanConfirmPlayWithoutClaim(const Position& position) const;

  [[nodiscard]] GameOutcome Outcome(const Position& position,
                                    std::span<const Move> legal_moves) const;
  // Call after Outcome reports that the game is still in play.
  [[nodiscard]] std::optional<DrawClaim> Claim(
      Position& position, std::span<const Move> legal_moves) const;

 private:
  [[nodiscard]] std::size_t CurrentRepetitions(const Position& position) const;
  [[nodiscard]] bool CanReachThreefold(const Position& position) const;
  [[nodiscard]] std::size_t Repetitions(const Position& snapshot,
                                        std::size_t positions_to_check) const;

  std::vector<Position> repetition_positions_;
};

}  // namespace stonewall

#endif  // STONEWALL_SRC_RULES_GAME_HISTORY_HPP_
