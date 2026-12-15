#include "square.hpp"

#include <iostream>
#include <string>

int main() {
    unsigned index{0};
    for (char rank{'1'}; rank <= '8'; ++rank) {
        for (char file{'a'}; file <= 'h'; ++file) {
            const std::string text{file, rank};
            const auto square = stonewall::Square::parse(text);
            if (!square || square->index() != index || square->coordinate() != text) {
                std::cerr << "Wrong square for " << text << '\n';
                return 1;
            }
            ++index;
        }
    }

    for (const auto text : {"", "a", "a0", "a9", "A1", "i1", "a10"}) {
        if (stonewall::Square::parse(text)) {
            std::cerr << "Accepted invalid square '" << text << "'\n";
            return 1;
        }
    }
}
