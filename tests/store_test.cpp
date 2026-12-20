//
// Created by Alex Chadwick on 20/12/2026.
//
#include <gtest/gtest.h>

#include "kv/store.hpp"

TEST(Store, GetReturnsValueThatWasSet) {
    kv::Store store;
    store.set("colour", "blue");
    EXPECT_EQ(store.get("colour"), "blue");
}