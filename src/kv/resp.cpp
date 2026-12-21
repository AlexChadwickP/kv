#include "kv/resp.hpp"

#include <charconv>
#include <system_error>

namespace kv::resp {

namespace {

constexpr std::string_view crlf = "\r\n";

struct Line {
    std::string_view text;
    std::size_t consumed;
};

std::optional<Line> read_line(std::string_view input) {
    const auto end = input.find(crlf);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    return Line{.text = input.substr(1, end - 1), .consumed = end + crlf.size()};
}

std::expected<std::int64_t, ParseError> parse_int64(std::string_view text) {
    std::int64_t value = 0;
    const char* const last = text.data() + text.size();
    const auto [stopped_at, error] = std::from_chars(text.data(), last, value);
    if (error != std::errc{} || stopped_at != last) {
        return std::unexpected(ParseError::InvalidInteger);
    }
    return value;
}

ParseResult parse_simple_string(std::string_view input) {
    const auto line = read_line(input);
    if (!line) {
        return std::nullopt;
    }
    return Parsed{.value = Value{SimpleString{std::string(line->text)}},
                  .consumed = line->consumed};
}

ParseResult parse_error(std::string_view input) {
    const auto line = read_line(input);
    if (!line) {
        return std::nullopt;
    }
    return Parsed{.value = Value{Error{std::string(line->text)}}, .consumed = line->consumed};
}

ParseResult parse_integer(std::string_view input) {
    const auto line = read_line(input);
    if (!line) {
        return std::nullopt;
    }
    const auto value = parse_int64(line->text);
    if (!value) {
        return std::unexpected(value.error());
    }
    return Parsed{.value = Value{*value}, .consumed = line->consumed};
}

ParseResult parse_bulk_string(std::string_view input) {
    const auto line = read_line(input);
    if (!line) {
        return std::nullopt;
    }

    const auto length = parse_int64(line->text);
    if (!length) {
        return std::unexpected(length.error());
    }

    if (*length == -1) {
        return Parsed{.value = Value{Null{}}, .consumed = line->consumed};
    }
    if (*length < 0) {
        return std::unexpected(ParseError::InvalidLength);
    }
    if (*length > max_bulk_length) {
        return std::unexpected(ParseError::TooLarge);
    }

    const auto size = static_cast<std::size_t>(*length);

    const auto data_at = line->consumed;
    const auto crlf_at = data_at + size;
    const auto end = crlf_at + crlf.size();

    if (input.size() < end) {
        return std::nullopt;
    }
    if (input.substr(crlf_at, crlf.size()) != crlf) {
        return std::unexpected(ParseError::MissingCrlf);
    }

    return Parsed{
        .value = Value{std::string(input.substr(data_at, size))},
        .consumed = end,
    };
}

ParseResult parse_value(std::string_view input, std::size_t depth);

ParseResult parse_array(const std::string_view input, const std::size_t depth) {
    const auto line = read_line(input);
    if (!line) {
        return std::nullopt;
    }

    const auto count = parse_int64(line->text);
    if (!count) {
        return std::unexpected(count.error());
    }

    if (*count == -1) {
        return Parsed{.value = Value{Null{}}, .consumed = line->consumed};
    }
    if (*count < 0) {
        return std::unexpected(ParseError::InvalidLength);
    }
    if (*count > max_array_length) {
        return std::unexpected(ParseError::TooLarge);
    }
    auto offset = line->consumed;
    const auto u_count = static_cast<std::size_t>(*count);
    Array items;

    for (std::size_t counted = 0; counted < u_count; ++counted) {
        auto result = parse_value(input.substr(offset, input.length()), depth + 1);
        if (!result) {
            return std::unexpected(result.error());
        }
        if (!result->has_value()) {
            return std::nullopt;
        }
        offset += (*result)->consumed;

        items.push_back(std::move((*result)->value));
    }

    return Parsed{.value = Value{std::move(items)}, .consumed = offset};
}

[[nodiscard]] ParseResult parse_value(std::string_view input, std::size_t depth) {
    if (depth > max_depth) {
        return std::unexpected(ParseError::TooDeep);
    }
    if (input.empty()) {
        return std::nullopt;
    }

    switch (input.front()) {
    case '+':
        return parse_simple_string(input);
    case '-':
        return parse_error(input);
    case ':':
        return parse_integer(input);
    case '$':
        return parse_bulk_string(input);
    case '*':
        return parse_array(input, depth);
    default:
        return std::unexpected(ParseError::UnknownType);
    }
}

} // namespace

ParseResult parse(std::string_view input) {
    return parse_value(input, 0);
}

} // namespace kv::resp