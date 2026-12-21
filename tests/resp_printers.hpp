#pragma once

#include <gtest/gtest.h>

#include <ostream>
#include <variant>

#include "kv/resp.hpp"

namespace kv::resp {

// Builds one callable out of several lambdas, so std::visit can pick
// the lambda matching the variant's current type.
template <typename... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

// Google Test looks these up by name, so they must be called PrintTo
// and live in the same namespace as the types they print.
inline void PrintTo(const Value& value, std::ostream* os) { // NOLINT(readability-identifier-naming)
    std::visit(
        overloaded{
            [os](const SimpleString& s) { *os << "SimpleString(" << testing::PrintToString(s.value) << ")"; },
            [os](const Error& e) { *os << "Error(" << testing::PrintToString(e.message) << ")"; },
            [os](std::int64_t i) { *os << "Integer(" << i << ")"; },
            [os](const std::string& s) { *os << "Bulk(" << testing::PrintToString(s) << ")"; },
            [os](const Array& items) {
                *os << "Array[";
                for (std::size_t i = 0; i < items.size(); ++i) {
                    if (i > 0) {
                        *os << ", ";
                    }
                    PrintTo(items[i], os);
                }
                *os << "]";
            },
            [os](const Null&) { *os << "Null"; },
        },
        value.data);
}

inline void PrintTo(const Parsed& parsed, std::ostream* os) { // NOLINT(readability-identifier-naming)
    *os << "Parsed{";
    PrintTo(parsed.value, os);
    *os << ", consumed=" << parsed.consumed << "}";
}

inline void PrintTo(ParseError error, std::ostream* os) { // NOLINT(readability-identifier-naming)
    *os << to_string(error);
}

} // namespace kv::resp