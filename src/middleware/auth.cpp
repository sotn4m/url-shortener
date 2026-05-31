#include "middleware/auth.h"

#include "middleware/request_utils.h"

#include <boost/beast/http.hpp>

#include <algorithm>

namespace shortener {

namespace {

namespace http = boost::beast::http;

bool secure_equals (std::string_view left, std::string_view right) {
  const std::size_t len = std::max (left.size (), right.size ());
  unsigned char result =
      static_cast<unsigned char> (left.size () != right.size ());
  for (std::size_t index = 0; index < len; ++index) {
    const unsigned char a =
        index < left.size () ? static_cast<unsigned char> (left[index]) : 0;
    const unsigned char b =
        index < right.size () ? static_cast<unsigned char> (right[index]) : 0;
    result |= a ^ b;
  }
  return result == 0;
}

http::message_generator unauthorized () {
  http::response<http::string_body> response {http::status::unauthorized, 11};
  response.set (http::field::content_type, "application/json");
  response.body () =
      R"({"error":"unauthorized","message":"Missing or invalid API key"})";
  response.prepare_payload ();
  return response;
}

}  // namespace

web::Middleware make_auth_middleware (std::string api_key) {
  return [api_key = std::move (api_key)] (web::RequestHandler next) {
    return [next = std::move (next), api_key = std::move (api_key)] (
               http::request<http::string_body>&& request,
               web::RequestContext context, web::RequestCompletion complete) {
      const std::string path = extract_path (request);
      const bool is_api = path.starts_with ("/api/");
      const bool is_public = path == "/api/health";
      if (!is_api || is_public) {
        next (std::move (request), std::move (context), std::move (complete));
        return;
      }

      const auto provided = request[http::field::authorization];
      const std::string expected = "Bearer " + api_key;
      if (!secure_equals (provided, expected)) {
        complete (unauthorized ());
        return;
      }

      next (std::move (request), std::move (context), std::move (complete));
    };
  };
}

}  // namespace shortener
