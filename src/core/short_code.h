#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace shortener {

std::string encode_base62 (std::uint64_t value);
std::optional<std::string> generate_code_from_id (std::int64_t id);

}  // namespace shortener
