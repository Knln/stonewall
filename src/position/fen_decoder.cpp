#include "position/chess_position.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <optional>
#include <string_view>
#include <system_error>

#include "position/chess_piece.hpp"
#include "position/chess_square.hpp"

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

bool ParsePiecePlacement(std::string_view piece_placement, Position& position) {
  // FEN starts at a8. Our bitboards start at a1.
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
      const auto piece = Piece::FromFenSymbol(symbol);
      const auto square = Square::FromFileRank(file_index, rank_index);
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

bool ParseCastlingRights(std::string_view remaining,
                         CastlingRights& castling_rights) {
  if (remaining == "-") {
    castling_rights = {false, false, false, false};
    return true;
  }
  // Reading each right once in FEN order leaves duplicates behind.
  const auto consume_right = [&remaining](char symbol) {
    if (!remaining.starts_with(symbol)) {
      return false;
    }
    remaining.remove_prefix(1);
    return true;
  };
  castling_rights = {consume_right('K'), consume_right('Q'), consume_right('k'),
                     consume_right('q')};
  return remaining.empty();
}

bool ParseMoveCounter(std::string_view field, unsigned& counter) {
  const auto field_end = field.data() + field.size();
  const auto [parsed_end, error] =
      std::from_chars(field.data(), field_end, counter);
  return error == std::errc{} && parsed_end == field_end;
}

}  // namespace

std::optional<Position> Position::FromFen(std::string_view fen) {
  const auto fields = SplitFenFields(fen);
  if (!fields) {
    return std::nullopt;
  }
  const auto& [piece_placement, active_colour, castling_field,
               en_passant_target, halfmove_field, fullmove_field] = *fields;
  if (active_colour != "w" && active_colour != "b") {
    return std::nullopt;
  }

  Position position{};
  position.bitboards_by_colour_.fill(ColourBitboards{{}});
  position.side_to_move =
      active_colour == "w" ? Colour::kWhite : Colour::kBlack;
  if (!ParsePiecePlacement(piece_placement, position) ||
      !ParseCastlingRights(castling_field, position.castling_rights) ||
      !ParseMoveCounter(halfmove_field, position.halfmove_clock) ||
      !ParseMoveCounter(fullmove_field, position.fullmove_number) ||
      position.fullmove_number == 0) {
    return std::nullopt;
  }

  // FEN records the target even if we have no pawn that can take.
  if (en_passant_target != "-") {
    position.en_passant_target_square =
        Square::FromAlgebraic(en_passant_target);
    const int target_rank = EnPassantTargetRank(position.side_to_move);
    if (!position.en_passant_target_square ||
        position.en_passant_target_square->rank() != target_rank) {
      return std::nullopt;
    }
  }
  return position;
}

}  // namespace stonewall
