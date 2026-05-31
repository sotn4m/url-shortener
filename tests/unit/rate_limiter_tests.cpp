#include "middleware/rate_limiter.h"

#include "RequestContext.h"

#include <boost/beast/http.hpp>

#include <cassert>

int main () {
  namespace http = boost::beast::http;

  bool downstream_called = false;
  auto middleware = shortener::make_rate_limiter_middleware (10, 1000);
  auto handler =
      middleware ([&downstream_called] (http::request<http::string_body>&&,
                                        web::RequestContext,
                                        web::RequestCompletion complete) {
        downstream_called = true;
        http::response<http::string_body> response {http::status::ok, 11};
        response.body () = "{}";
        response.prepare_payload ();
        complete (std::move (response));
      });

  auto make_request = [] {
    http::request<http::string_body> request {http::verb::post, "/api/urls",
                                              11};
    request.body () = R"({"url":"https://example.com"})";
    request.prepare_payload ();
    return request;
  };

  web::RequestContext context {.request_id = "1",
                               .remote_address = "127.0.0.1"};
  handler (make_request (), context, [] (http::message_generator&&) {});
  assert (downstream_called);
  return 0;
}
