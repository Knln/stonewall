#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace stonewall {

class Square {
public:
    [[nodiscard]] static constexpr std::optional<Square> from_algebraic(std::string_view coordinate) noexcept {
        if (coordinate.size() != 2 || coordinate[0] < 'a' || coordinate[0] > 'h' ||
            coordinate[1] < '1' || coordinate[1] > '8') {
            return std::nullopt;
        }
        return Square{8 * (coordinate[1] - '1') + (coordinate[0] - 'a')};
    }

    [[nodiscard]] constexpr unsigned bit_index() const noexcept { return bit_index_; }

    [[nodiscard]] std::string to_algebraic() const {
        return {static_cast<char>('a' + bit_index_ % 8), static_cast<char>('1' + bit_index_ / 8)};
    }

    constexpr bool operator==(const Square&) const = default;

private:
    explicit constexpr Square(int square_index) noexcept
        : bit_index_{static_cast<unsigned char>(square_index)} {}

    unsigned char bit_index_;
};

}
