#include "position.hpp"

#include <iostream>
#include <string_view>

static void print_board(const stonewall::Position& position) {
    for (char rank = '8'; rank >= '1'; --rank) {
        std::cout << rank;
        for (char file = 'a'; file <= 'h'; ++file) {
            const char coordinate[]{file, rank, '\0'};
            const auto piece = position.at(stonewall::Square::parse(coordinate).value());
            std::cout << ' ' << (piece ? piece->symbol() : '.');
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}

int main(int argc, char* argv[]) {
    bool version = false;
    bool board = false;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--version") {
            version = true;
        } else if (argument == "--board") {
            board = true;
        } else if (argument != "--help") {
            std::cerr << "error: unknown argument: " << argument << '\n';
            return 2;
        }
    }

    if (version) {
        std::cout << "Stonewall " << STONEWALL_VERSION << '\n';
    } else if (board) {
        print_board(stonewall::Position{});
    } else {
        std::cout << "Usage: stonewall [--help | --version | --board]\n"
                     "C++23 chess engine. Moves and search are not implemented.\n"
                     "  --help     Show this help (also the default)\n"
                     "  --version  Show the project version\n"
                     "  --board    Show the starting position\n";
    }
}
