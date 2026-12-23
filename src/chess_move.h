#ifndef STONEWALL_SRC_CHESS_MOVE_H_
#define STONEWALL_SRC_CHESS_MOVE_H_

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "chess_position.hpp"
#include "chess_square.hpp"

namespace stonewall {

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
    return DecodeSquare(bits_);
  }

  [[nodiscard]] constexpr Square to() const {
    return DecodeSquare(bits_ >> kToShift);
  }

  [[nodiscard]] constexpr MoveType type() const {
    return static_cast<MoveType>(bits_ >> kTypeShift);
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

  static void AppendCandidates(Square from, Square to, MoveType type,
                               std::vector<Move>& moves) {
    if (type != MoveType::kPromotion) {
      moves.push_back(Move(from, to, type));
      return;
    }
    for (unsigned index = 0; index < kPromotionSymbols.size(); ++index) {
      moves.push_back(Move(from, to, type, index));
    }
  }

  // We only need six bits per square. That leaves four bits for the
  // promotion piece and move type whilst keeping each move to two bytes.
  static constexpr int kToShift = 6;
  static constexpr int kPromotionShift = 12;
  static constexpr int kTypeShift = 14;

  // Keep these in the same order. We only store the two-bit index.
  static constexpr PieceType kPromotionPieces[] = {
      PieceType::kKnight, PieceType::kBishop, PieceType::kRook,
      PieceType::kQueen};
  static constexpr std::string_view kPromotionSymbols = "nbrq";

  constexpr Move(Square from, Square to, MoveType type,
                 unsigned promotion_index = 0)
      : bits_(static_cast<std::uint16_t>(
            from.bit_index() | (to.bit_index() << kToShift) |
            (promotion_index << kPromotionShift) |
            (static_cast<unsigned>(type) << kTypeShift))) {}

  static constexpr Square DecodeSquare(int bits) {
    return *Square::FromBitIndex(bits & 63);
  }

  constexpr unsigned PromotionIndex() const {
    return (bits_ >> kPromotionShift) & 3u;
  }

  std::uint16_t bits_;
};

static_assert(sizeof(Move) == sizeof(std::uint16_t));

}  // namespace stonewall

#endif  // STONEWALL_SRC_CHESS_MOVE_H_
