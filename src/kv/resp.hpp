//
// Created by Alex Chadwick on 21/12/2026.
//

#pragma once
#include <expected>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace kv::resp {
inline constexpr std::size_t max_depth = 32;
inline constexpr std::int64_t max_bulk_length = std::int64_t{512} * 1024 * 1024;
inline constexpr std::int64_t max_array_length = 1024 * 1024;

struct SimpleString {
    std::string value;
    bool operator==(const SimpleString&) const = default;
};

struct Error {
    std::string message;
    bool operator==(const Error&) const = default;
};

struct Null {
    bool operator==(const Null&) const = default;
};

struct Value;
using Array = std::vector<Value>;

struct Value {
    std::variant<SimpleString, Error, std::int64_t, std::string, Array, Null> data;
    bool operator==(const Value&) const = default;
};

struct Parsed {
    Value value;
    std::size_t consumed;
    bool operator==(const Parsed&) const = default;
};

enum class ParseError {
    UnknownType,
    InvalidInteger,
    InvalidLength,
    MissingCrlf,
    TooLarge,
    TooDeep
};

using ParseResult = std::expected<std::optional<Parsed>, ParseError>;

[[nodiscard]] ParseResult parse(std::string_view input);
}
