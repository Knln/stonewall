#include "chess_position.hpp"

#include <initializer_list>
#include <iostream>
#include <string_view>

using stonewall::Bitboard;
using stonewall::Colour;
using stonewall::Piece;
using stonewall::PieceType;
using stonewall::Position;
using stonewall::Square;

static Bitboard squares(std::initializer_list<std::string_view> coordinates) {
    Bitboard result{};
    for (const auto coordinate : coordinates) {
        result |= Bitboard{1} << Square::from_algebraic(coordinate).value().bit_index();
    }
    return result;
}

static bool expect_attacks(const Position& position, std::string_view origin, Bitboard expected) {
    const auto actual = position.attacks_from(Square::from_algebraic(origin).value());
    if (actual != expected) {
        std::cerr << "Wrong attacks from " << origin << '\n';
        return false;
    }
    return true;
}

static bool AttackQueriesAgree(const Position& position, std::string_view name) {
    for (const auto colour : {Colour::white, Colour::black}) {
        const Bitboard attacks = position.attacks_by(colour);
        for (int index = 0; index < 64; ++index) {
            const auto target =
                Square::from_file_rank(index % 8, index / 8).value();
            const bool expected = (attacks & target.mask()) != 0;
            if (position.IsSquareAttacked(target, colour) != expected) {
                const auto side = colour == Colour::white ? "white" : "black";
                std::cerr << name << ": wrong " << side << " attack on "
                          << target.to_algebraic() << '\n';
                return false;
            }
        }
    }
    return true;
}

int main() {
    if (!AttackQueriesAgree(Position{}, "Starting position")) {
        return 1;
    }

    const auto central_knight =
        Position::decode_fen("7k/8/8/8/3N4/8/8/K7 w - - 0 1").value();
    const auto knight_attacks =
        squares({"b3", "b5", "c2", "c6", "e2", "e6", "f3", "f5"});
    if (!expect_attacks(central_knight, "d4", knight_attacks) ||
        !AttackQueriesAgree(central_knight, "Knight on d4")) {
        return 1;
    }

    const auto central_king =
        Position::decode_fen("7k/8/8/8/3K4/8/8/8 w - - 0 1").value();
    const auto king_attacks =
        squares({"c3", "c4", "c5", "d3", "d5", "e3", "e4", "e5"});
    if (!expect_attacks(central_king, "d4", king_attacks) ||
        !AttackQueriesAgree(central_king, "King on d4")) {
        return 1;
    }

    const auto edges = Position::decode_fen("n6k/5p1p/8/8/8/8/P1P5/K6N w - - 0 1").value();
    if (!expect_attacks(edges, "a1", squares({"a2", "b1", "b2"})) ||
        !expect_attacks(edges, "h8", squares({"g7", "g8", "h7"})) ||
        !expect_attacks(edges, "h1", squares({"f2", "g3"})) ||
        !expect_attacks(edges, "a8", squares({"b6", "c7"})) ||
        !expect_attacks(edges, "a2", squares({"b3"})) ||
        !expect_attacks(edges, "h7", squares({"g6"})) ||
        !expect_attacks(edges, "c2", squares({"b3", "d3"})) ||
        !expect_attacks(edges, "f7", squares({"e6", "g6"})) ||
        !expect_attacks(edges, "d4", 0) ||
        !AttackQueriesAgree(edges, "Board edges")) {
        return 1;
    }

    const auto white_attacks = squares({"a2", "b1", "b2", "f2", "g3", "b3", "d3"});
    const auto black_attacks = squares({"g7", "g8", "h7", "b6", "c7", "g6", "e6"});
    if (edges.attacks_by(Colour::white) != white_attacks || edges.attacks_by(Colour::black) != black_attacks) {
        std::cerr << "Wrong combined attacks by colour\n";
        return 1;
    }

    auto blocked = Position::decode_fen("7k/8/1P1p1p2/8/1p1R1P2/8/1p1P1P2/4K3 b - - 0 1").value();
    const auto d4 = Square::from_algebraic("d4").value();
    const auto rook_attacks = squares({"d5", "d6", "d3", "d2", "c4", "b4", "e4", "f4"});
    const auto bishop_attacks = squares({"c5", "b6", "e5", "f6", "c3", "b2", "e3", "f2"});
    if (!expect_attacks(blocked, "d4", rook_attacks) ||
        !AttackQueriesAgree(blocked, "Blocked rook")) {
        return 1;
    }
    blocked.set_piece(d4, Piece{Colour::white, PieceType::bishop});
    if (!expect_attacks(blocked, "d4", bishop_attacks) ||
        !AttackQueriesAgree(blocked, "Blocked bishop")) {
        return 1;
    }
    blocked.set_piece(d4, Piece{Colour::white, PieceType::queen});
    if (!expect_attacks(blocked, "d4", rook_attacks | bishop_attacks) ||
        !AttackQueriesAgree(blocked, "Blocked queen")) {
        return 1;
    }

    const auto pinned = Position::decode_fen("k3r3/8/8/8/8/8/4N3/4K3 w - - 0 1").value();
    if (!AttackQueriesAgree(pinned, "Pinned knight")) {
        return 1;
    }
    const auto black_rook = squares({"a8", "b8", "c8", "d8", "f8", "g8", "h8",
                                     "e7", "e6", "e5", "e4", "e3", "e2"});
    const auto black_king = squares({"a7", "b7", "b8"});
    if (!expect_attacks(pinned, "e8", black_rook) ||
        pinned.attacks_by(Colour::black) != (black_rook | black_king)) {
        std::cerr << "Wrong black attacks along the pin\n";
        return 1;
    }
    const auto knight = squares({"c1", "c3", "d4", "f4", "g1", "g3"});
    const auto king = squares({"d1", "d2", "e2", "f1", "f2"});
    if (!expect_attacks(pinned, "e2", knight) || pinned.attacks_by(Colour::white) != (knight | king)) {
        std::cerr << "Pinned knight missing from white attacks\n";
        return 1;
    }
}
