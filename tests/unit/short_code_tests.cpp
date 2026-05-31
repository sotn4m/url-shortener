#include "core/short_code.h"

#include <cassert>

int main () {
  assert (shortener::encode_base62 (0) == "0");
  assert (shortener::encode_base62 (61) == "Z");
  assert (shortener::encode_base62 (62) == "10");

  const auto generated = shortener::generate_code_from_id (12345);
  assert (generated.has_value ());
  assert (!generated->empty ());

  const auto invalid = shortener::generate_code_from_id (-1);
  assert (!invalid.has_value ());
  return 0;
}
