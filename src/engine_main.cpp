#include "chess_position.hpp"

#include <iostream>
#include <string_view>

static void print_position(const stonewall::Position& position) {
    for (char rank_digit = '8'; rank_digit >= '1'; --rank_digit) {
        std::cout << rank_digit;
        for (char file_letter = 'a'; file_letter <= 'h'; ++file_letter) {
            const char square_name[]{file_letter, rank_digit, '\0'};
            const auto piece = position.piece_on(stonewall::Square::from_algebraic(square_name).value());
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
