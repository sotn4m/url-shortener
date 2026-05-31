#include "core/url_validator.h"

#include <array>
#include <cctype>

namespace shortener {

bool is_valid_http_url (std::string_view url) {
  if (url.size () < 10 || url.size () > 2048) {
    return false;
  }

  const bool has_http = url.starts_with ("http://");
  const bool has_https = url.starts_with ("https://");
  if (!has_http && !has_https) {
    return false;
  }

  for (const char ch : url) {
    if (ch == '\n' || ch == '\r' || ch == '\t') {
      return false;
    }
  }
  return true;
}

bool is_valid_short_code (std::string_view code) {
  if (code.size () < 3 || code.size () > 16) {
    return false;
  }
  for (const unsigned char ch : code) {
    if (!std::isalnum (ch) && ch != '-' && ch != '_') {
      return false;
    }
  }
  return true;
}

bool is_reserved_short_code (std::string_view code) {
  static constexpr std::array<std::string_view, 4> kReserved = {
      "api", "health", "metrics", "favicon.ico"};
  for (const auto value : kReserved) {
    if (code == value) {
      return true;
    }
  }
  return false;
}

}  // namespace shortener
