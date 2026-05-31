#include "core/short_code.h"

#include <algorithm>

namespace shortener {

namespace {
constexpr char kAlphabet[] =
    "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
constexpr std::size_t kBase = sizeof (kAlphabet) - 1;
}  // namespace

std::string encode_base62 (std::uint64_t value) {
  if (value == 0) {
    return "0";
  }

  std::string encoded;
  while (value > 0) {
    encoded.push_back (kAlphabet[value % kBase]);
    value /= kBase;
  }
  std::reverse (encoded.begin (), encoded.end ());
  return encoded;
}

std::optional<std::string> generate_code_from_id (std::int64_t id) {
  if (id <= 0) {
    return std::nullopt;
  }
  return encode_base62 (static_cast<std::uint64_t> (id));
}

}  // namespace shortener
