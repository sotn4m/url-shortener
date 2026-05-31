#include "core/url_validator.h"

#include <cassert>

int main () {
  assert (shortener::is_valid_http_url ("https://example.com"));
  assert (shortener::is_valid_http_url ("http://example.com/path"));
  assert (!shortener::is_valid_http_url ("javascript:alert(1)"));

  assert (shortener::is_valid_short_code ("abc123"));
  assert (!shortener::is_valid_short_code ("a"));
  assert (!shortener::is_valid_short_code ("code with spaces"));

  assert (shortener::is_reserved_short_code ("api"));
  assert (!shortener::is_reserved_short_code ("abc"));
  return 0;
}
