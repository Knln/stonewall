#ifndef STONEWALL_SRC_EVALUATION_EVALUATION_HPP_
#define STONEWALL_SRC_EVALUATION_EVALUATION_HPP_

namespace stonewall {

struct Position;

// Positive scores favour the side to move. Search handles mate and draws.
[[nodiscard]] int Evaluate(const Position& position);

}  // namespace stonewall

#endif  // STONEWALL_SRC_EVALUATION_EVALUATION_HPP_
