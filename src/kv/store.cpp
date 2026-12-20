//
// Created by Alex Chadwick on 20/12/2026.
//
#include "kv/store.hpp"

namespace kv {

    void Store::set(std::string /*key*/, std::string /*value*/) {
    }

    std::optional<std::string> Store::get(std::string_view /*key*/) const {
        return std::nullopt;
    }

} // namespace kv