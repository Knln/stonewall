#ifndef STONEWALL_SRC_POSITION_CHESS_MOVE_HPP_
#define STONEWALL_SRC_POSITION_CHESS_MOVE_HPP_

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

namespace stonewall {

struct Position;

// An ordinary capture fits in kNormal. The board already tells us what's
// on the destination square. En passant takes a pawn on a different square.
enum class MoveType { kNormal, kPromotion, kEnPassant, kCastling };

class Move {
 public:
  // We need the board here. e5d6 can be a normal capture or en passant.
  // This doesn't tell us whether the move is legal.
  [[nodiscard]] static std::optional<Move> FromUci(std::string_view uci,
                                                   const Position& position);
  [[nodiscard]] std::string ToUci() const;

  [[nodiscard]] constexpr Square from() const {
    return DecodeSquare(packed_move_);
  }

  [[nodiscard]] constexpr Square to() const {
    return DecodeSquare(packed_move_ >> kDestinationShift);
  }

  [[nodiscard]] constexpr MoveType type() const {
    return static_cast<MoveType>(packed_move_ >> kMoveTypeShift);
  }

  [[nodiscard]] constexpr std::optional<PieceType> promotion() const {
    if (type() != MoveType::kPromotion) {
      return std::nullopt;
    }
    return kPromotionPieces[PromotionIndex()];
  }

  constexpr bool operator==(const Move&) const = default;

 private:
  // The generator already knows the move type. Skip the UCI round trip.
  friend void GeneratePseudoLegalMoves(const Position&, std::vector<Move>&);
  friend bool HasLegalMove(const Position&);

  static void AppendCandidates(Square from, Square to, MoveType type,
                               std::vector<Move>& moves);

  // We only need six bits per square. That leaves four bits for the
  // promotion piece and move type whilst keeping each move to two bytes.
  static constexpr int kDestinationShift = 6;
  static constexpr int kPromotionShift = 12;
  static constexpr int kMoveTypeShift = 14;

  // Keep these in UCI symbol order (nbrq). We only store the two-bit index.
  static constexpr PieceType kPromotionPieces[] = {
      PieceType::kKnight, PieceType::kBishop, PieceType::kRook,
      PieceType::kQueen};

  constexpr Move(Square from, Square to, MoveType type,
                 unsigned promotion_index = 0)
      : packed_move_(static_cast<std::uint16_t>(
            from.bit_index() | (to.bit_index() << kDestinationShift) |
            (promotion_index << kPromotionShift) |
            (static_cast<unsigned>(type) << kMoveTypeShift))) {}

  static constexpr Square DecodeSquare(int bits) {
    return *Square::FromBitIndex(bits & 63);
  }

  constexpr unsigned PromotionIndex() const {
    return (packed_move_ >> kPromotionShift) & 3u;
  }

  std::uint16_t packed_move_;
};

static_assert(sizeof(Move) == sizeof(std::uint16_t));

}  // namespace stonewall

#endif  // STONEWALL_SRC_POSITION_CHESS_MOVE_HPP_
