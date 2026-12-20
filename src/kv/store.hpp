#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace kv {

class Store {
  public:
    void set(std::string key, std::string value);
    [[nodiscard]] std::optional<std::string> get(std::string_view key) const;

  private:
    std::unordered_map<std::string, std::string> data_;
};

} // namespace kv
