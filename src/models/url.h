#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace shortener {

struct UrlRecord {
  std::int64_t id {0};
  std::string short_code;
  std::string original_url;
  std::int64_t clicks {0};
  std::string created_at;
  std::string updated_at;
  std::optional<std::string> expires_at;
  bool is_active {true};
};

}  // namespace shortener
