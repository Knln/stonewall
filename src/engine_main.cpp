#include "chess_position.hpp"

#include <iostream>
#include <string_view>

static void print_position(const stonewall::Position& position) {
    for (int rank_index = 7; rank_index >= 0; --rank_index) {
        std::cout << rank_index + 1;
        for (int file_index = 0; file_index < 8; ++file_index) {
            const auto square = stonewall::Square::from_file_rank(file_index, rank_index).value();
            const auto piece = position.piece_on(square);
            std::cout << ' ' << (piece ? piece->fen_symbol() : '.');
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}

int main(int argc, char* argv[]) {
    bool show_version = false;
    bool show_starting_position = false;
    for (int argument_index = 1; argument_index < argc; ++argument_index) {
        const std::string_view argument{argv[argument_index]};
        if (argument == "--version") {
            show_version = true;
        } else if (argument == "--board") {
            show_starting_position = true;
        } else if (argument != "--help") {
            std::cerr << "error: unknown argument: " << argument << '\n';
            return 2;
        }
    }

    if (show_version) {
        std::cout << "Stonewall " << STONEWALL_VERSION << '\n';
    } else if (show_starting_position) {
        print_position(stonewall::Position{});
    } else {
        std::cout << "Usage: stonewall [--help | --version | --board]\n"
                     "C++23 chess engine. Moves and search are not implemented.\n"
                     "  --help     Show this help (also the default)\n"
                     "  --version  Show the project version\n"
                     "  --board    Show the starting position\n";
    }
}
