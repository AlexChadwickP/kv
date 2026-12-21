//
// Created by Alex Chadwick on 21/12/2026.
//
#include <gtest/gtest.h>

#include "kv/resp.hpp"

using namespace kv::resp;

// The tests
/*
*2\r\n$3\r\nGET\r\n$1\r\nk\r\n → an array of two bulk strings
that same array cut off at any point → incomplete. Loop over every prefix length in one test, since a bug often only shows up at one particular cut.
*0\r\n → empty array, and *-1\r\n → Null{}
?x\r\n → UnknownType
two values back to back (+A\r\n+B\r\n) → parses A with consumed 4. Parsing again from offset 4 gives B.
a huge bulk length → TooLarge, and deeply nested arrays → TooDeep
*/

namespace {
void expect_parsed(std::string_view input, const Value& value, std::size_t consumed) {
    const auto result = parse(input);
    ASSERT_TRUE(result.has_value()) << "unexpected parse error";
    ASSERT_TRUE(result->has_value()) << "unexpectedly incomplete";
    EXPECT_EQ(**result, (Parsed{value, consumed}));
}

void expect_incomplete(std::string_view input) {
    const auto result = parse(input);
    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(result->has_value()) << "expected incomplete, but parsed a value";
}

void expect_error(std::string_view input, const ParseError& error) {
    const auto result = parse(input);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
}

Value bulk(std::string text) { return Value{std::move(text)}; }
Value simple(std::string text) { return Value{SimpleString{std::move(text)}}; }
Value integer(std::int64_t number) { return Value{number}; }
Value array(Array items) { return Value{std::move(items)}; }

void expect_every_prefix_incomplete(std::string_view full) {
    for (std::size_t length = 0; length < full.size(); ++length) {
        SCOPED_TRACE(testing::Message() << "prefix length " << length);
        expect_incomplete(full.substr(0, length));
    }
}

// "*1\r\n" repeated `levels` times, then ":1\r\n" at the bottom.
std::string nested_arrays(std::size_t levels) {
    std::string input;
    for (std::size_t i = 0; i < levels; ++i) {
        input += "*1\r\n";
    }
    input += ":1\r\n";
    return input;
}

}

//region SimpleString
TEST(RespParse, ParseSimpleString) {
    expect_parsed("+OK\r\n", Value{SimpleString{"OK"}}, 5);
}

TEST(RespParse, UnknownTypeIsError) {
    expect_error("OK\r\n", ParseError::UnknownType);
}

TEST(RespParse, SimpleStringWithoutCrlfIsIncomplete) {
    expect_incomplete("+OK");
}

TEST(RespParse, SimpleStringWithOnlyCrIsIncomplete) {
    expect_incomplete("+OK\r");
}
//endregion

//region Errors
TEST(RespParse, ParseError) {
    expect_parsed("-ERR oops\r\n", Value{Error{"ERR oops"}}, 11);
}
//endregion

//region Integers
TEST(RespParse, ParseInt) {
    expect_parsed(":42\r\n", Value{42}, 5);
}

TEST(RespParse, ParseNegativeInt) {
    expect_parsed(":-7\r\n", Value{-7}, 5);
}

TEST(RespParse, InvalidInteger) {
    expect_error(":abc\r\n", ParseError::InvalidInteger);
    expect_error(":42cde\r\n", ParseError::InvalidInteger);
}
//endregion

//region BulkString
TEST(RespParse, BulkString) {
    expect_parsed("$5\r\nhello\r\n", Value{std::string{"hello"}}, 11);
}

TEST(RespParse, EmptyBulkString) {
    expect_parsed("$0\r\n\r\n", Value{std::string{}}, 6);
}

TEST(RespParse, NullBulkString) {
    expect_parsed("$-1\r\n", Value{Null{}}, 5);
}

TEST(RespParse, BulkStringCanContainCrlf) {
    expect_parsed("$7\r\nhe\r\nllo\r\n", Value{std::string{"he\r\nllo"}}, 13);
}

TEST(RespParse, BulkStringLeavesFollowingDataUnconsumed) {
    expect_parsed("$5\r\nhello\r\n+OK\r\n", Value{std::string{"hello"}}, 11);
}

TEST(RespParse, EveryPrefixOfBulkStringIsIncomplete) {
    constexpr std::string_view full = "$5\r\nhello\r\n";
    for (std::size_t length = 0; length < full.size(); ++length) {
        SCOPED_TRACE(testing::Message() << "prefix length " << length);
        expect_incomplete(full.substr(0, length));
    }
}

TEST(RespParse, BulkStringNotFollowedByCrlfIsError) {
    expect_error("$5\r\nhelloXX", ParseError::MissingCrlf);
}

TEST(RespParse, BulkStringWithNonNumericLengthIsError) {
    expect_error("$abc\r\n", ParseError::InvalidInteger);
}

TEST(RespParse, BulkStringLengthThatOverflowsInt64IsError) {
    expect_error("$99999999999999999999\r\n", ParseError::InvalidInteger);
}

TEST(RespParse, NegativeBulkStringLengthOtherThanMinusOneIsError) {
    expect_error("$-2\r\n", ParseError::InvalidLength);
}
//endregion

//region Arrays
TEST(RespParse, ArrayOfBulkStrings) {
    expect_parsed("*2\r\n$3\r\nGET\r\n$1\r\nk\r\n", array({bulk("GET"), bulk("k")}), 20);
}

TEST(RespParse, EmptyArray) {
    expect_parsed("*0\r\n", array({}), 4);
}

TEST(RespParse, NullArray) {
    expect_parsed("*-1\r\n", Value{Null{}}, 5);
}

TEST(RespParse, ArrayOfMixedTypes) {
    expect_parsed("*3\r\n:1\r\n+two\r\n$5\r\nthree\r\n",
                  array({integer(1), simple("two"), bulk("three")}), 25);
}

TEST(RespParse, NestedArrays) {
    expect_parsed("*2\r\n*2\r\n:1\r\n:2\r\n*1\r\n+three\r\n",
                  array({array({integer(1), integer(2)}), array({simple("three")})}), 28);
}

TEST(RespParse, ArrayLeavesFollowingDataUnconsumed) {
    expect_parsed("*1\r\n:1\r\n+OK\r\n", array({integer(1)}), 8);
}

TEST(RespParse, EveryPrefixOfArrayIsIncomplete) {
    expect_every_prefix_incomplete("*2\r\n$3\r\nGET\r\n$1\r\nk\r\n");
}

TEST(RespParse, EveryPrefixOfNestedArrayIsIncomplete) {
    expect_every_prefix_incomplete("*2\r\n*2\r\n:1\r\n:2\r\n*1\r\n+three\r\n");
}

TEST(RespParse, ArrayWithNonNumericCountIsError) {
    expect_error("*abc\r\n", ParseError::InvalidInteger);
}

TEST(RespParse, NegativeArrayCountOtherThanMinusOneIsError) {
    expect_error("*-2\r\n", ParseError::InvalidLength);
}

TEST(RespParse, ArrayCountOverLimitIsError) {
    const auto input = "*" + std::to_string(max_array_length + 1) + "\r\n";
    expect_error(input, ParseError::TooLarge);
}

TEST(RespParse, ErrorInElementIsReturned) {
    expect_error("*2\r\n:1\r\n?x\r\n", ParseError::UnknownType);
}

TEST(RespParse, ErrorInNestedElementIsReturned) {
    expect_error("*1\r\n*1\r\n:abc\r\n", ParseError::InvalidInteger);
}

TEST(RespParse, NestingUpToMaxDepthIsAllowed) {
    const auto input = nested_arrays(max_depth);
    const auto result = parse(input);
    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->has_value());
    EXPECT_EQ((*result)->consumed, input.size());
}

TEST(RespParse, NestingBeyondMaxDepthIsError) {
    expect_error(nested_arrays(max_depth + 1), ParseError::TooDeep);
}
//endregion