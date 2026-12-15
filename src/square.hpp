#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace stonewall {

class Square {
public:
    [[nodiscard]] static constexpr std::optional<Square> parse(std::string_view text) noexcept {
        if (text.size() != 2 || text[0] < 'a' || text[0] > 'h' ||
            text[1] < '1' || text[1] > '8') {
            return std::nullopt;
        }
        return Square{8 * (text[1] - '1') + (text[0] - 'a')};
    }

    [[nodiscard]] constexpr unsigned index() const noexcept { return index_; }

    [[nodiscard]] std::string coordinate() const {
        return {static_cast<char>('a' + index_ % 8), static_cast<char>('1' + index_ / 8)};
    }

    constexpr bool operator==(const Square&) const = default;

private:
    explicit constexpr Square(int index) noexcept : index_{static_cast<unsigned char>(index)} {}

    unsigned char index_;
};

} // namespace stonewall
