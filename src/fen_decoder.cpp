#include "chess_position.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <optional>
#include <string_view>

namespace stonewall {
namespace {

using FenFields = std::array<std::string_view, 6>;

std::optional<FenFields> SplitFenFields(std::string_view fen) {
  FenFields fields;
  for (std::size_t i = 0; i < fields.size() - 1; ++i) {
    const auto space = fen.find(' ');
    if (space == 0 || space == std::string_view::npos) {
      return std::nullopt;
    }
    fields[i] = fen.substr(0, space);
    fen.remove_prefix(space + 1);
  }
  if (fen.empty() || fen.contains(' ')) {
    return std::nullopt;
  }
  fields.back() = fen;
  return fields;
}

bool parse_piece_placement(std::string_view piece_placement, Position& position) {
    int rank_index{7};
    int file_index{0};
    bool previous_was_digit{false};
    for (const char symbol : piece_placement) {
        const bool is_digit = symbol >= '1' && symbol <= '8';
        if (symbol == '/') {
            if (file_index != 8 || rank_index == 0) {
                return false;
            }
            --rank_index;
            file_index = 0;
        } else if (is_digit) {
            file_index += symbol - '0';
            if (previous_was_digit || file_index > 8) {
                return false;
            }
        } else {
            const auto piece = Piece::from_fen_symbol(symbol);
            const auto square = Square::from_file_rank(file_index, rank_index);
            if (!piece || !square) {
                return false;
            }
            position.set_piece(*square, piece);
            ++file_index;
        }
        previous_was_digit = is_digit;
    }
    return rank_index == 0 && file_index == 8;
}

bool parse_castling_rights(std::string_view remaining, CastlingRights& castling_rights) {
    if (remaining == "-") {
        castling_rights = {false, false, false, false};
        return true;
    }
    const auto consume_right = [&remaining](char symbol) {
        if (!remaining.starts_with(symbol)) {
            return false;
        }
        remaining.remove_prefix(1);
        return true;
    };
    castling_rights = {consume_right('K'), consume_right('Q'),
                       consume_right('k'), consume_right('q')};
    return remaining.empty();
}

bool parse_move_counter(std::string_view field, unsigned& counter) {
    const auto field_end = field.data() + field.size();
    const auto [parsed_end, error] = std::from_chars(field.data(), field_end, counter);
    return error == std::errc{} && parsed_end == field_end;
}

}

std::optional<Position> Position::decode_fen(std::string_view fen) {
    const auto fields = SplitFenFields(fen);
    if (!fields) {
        return std::nullopt;
    }
    const auto& [piece_placement, active_colour, castling_field, en_passant_target,
                 halfmove_field, fullmove_field] = *fields;
    if (active_colour != "w" && active_colour != "b") {
        return std::nullopt;
    }

    Position position{};
    position.bitboards_by_colour_.fill(ColourBitboards{{}});
    position.side_to_move = active_colour == "w" ? Colour::white : Colour::black;
    if (!parse_piece_placement(piece_placement, position) ||
        !parse_castling_rights(castling_field, position.castling_rights) ||
        !parse_move_counter(halfmove_field, position.halfmove_clock) ||
        !parse_move_counter(fullmove_field, position.fullmove_number) ||
        position.fullmove_number == 0) {
        return std::nullopt;
    }
    if (en_passant_target != "-") {
        position.en_passant_square = Square::from_algebraic(en_passant_target);
        if (!position.en_passant_square || en_passant_target[1] != (active_colour == "w" ? '6' : '3')) {
            return std::nullopt;
        }
    }
    return position;
}

}
