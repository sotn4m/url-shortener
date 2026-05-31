#pragma once

#include <string_view>

namespace shortener {

bool is_valid_http_url (std::string_view url);
bool is_valid_short_code (std::string_view code);
bool is_reserved_short_code (std::string_view code);

}  // namespace shortener
