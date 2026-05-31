#include "middleware/request_logger.h"

#include "Builder.h"
#include "Serialize.h"

#include <boost/beast/http.hpp>

#include <chrono>
#include <iostream>
#include <string>

namespace shortener {

namespace {
namespace http = boost::beast::http;
using SteadyClock = std::chrono::steady_clock;
}  // namespace

web::Middleware make_request_logger_middleware () {
  return [] (web::RequestHandler next) {
    return [next = std::move (next)] (
               http::request<http::string_body>&& request,
               web::RequestContext context, web::RequestCompletion complete) {
      const auto started = SteadyClock::now ();
      const std::string method {request.method_string ()};
      const std::string target {request.target ()};
      const std::string request_id = context.request_id;
      const std::string remote_address = context.remote_address;

      next (std::move (request), std::move (context),
            [started, method, target, request_id, remote_address,
             complete = std::move (complete)] (
                http::message_generator&& response) mutable {
              const auto elapsed_ms =
                  std::chrono::duration_cast<std::chrono::milliseconds> (
                      SteadyClock::now () - started)
                      .count ();
              std::cout << json::serialize (json::object ({
                               {"request_id", request_id},
                               {"remote", remote_address},
                               {"method", method},
                               {"path", target},
                               {"latency_ms", elapsed_ms},
                           }))
                        << '\n';
              complete (std::move (response));
            });
    };
  };
}

}  // namespace shortener
