#include "middleware/rate_limiter.h"

#include "middleware/request_utils.h"

#include <boost/beast/http.hpp>

#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

namespace shortener {

namespace {
namespace http = boost::beast::http;
using SteadyClock = std::chrono::steady_clock;

struct BucketState {
  double tokens {0.0};
  SteadyClock::time_point last_refill {};
  SteadyClock::time_point last_seen {};
};

http::message_generator too_many_requests () {
  http::response<http::string_body> response {http::status::too_many_requests,
                                              11};
  response.set (http::field::content_type, "application/json");
  response.set (http::field::retry_after, "60");
  response.body () =
      R"({"error":"rate_limited","message":"Rate limit exceeded"})";
  response.prepare_payload ();
  return response;
}

class Limiter {
 public:
  explicit Limiter (std::size_t tokens_per_minute)
      : capacity_ (static_cast<double> (tokens_per_minute)),
        refill_per_second_ (capacity_ / 60.0) {}

  bool allow (const std::string& key) {
    std::scoped_lock lock (mutex_);
    ++access_count_;
    auto& bucket = buckets_[key];
    const auto now = SteadyClock::now ();
    if (bucket.last_refill == SteadyClock::time_point {}) {
      bucket.last_refill = now;
      bucket.tokens = capacity_;
    }

    const auto elapsed =
        std::chrono::duration_cast<std::chrono::duration<double>> (
            now - bucket.last_refill)
            .count ();
    bucket.tokens =
        std::min (capacity_, bucket.tokens + elapsed * refill_per_second_);
    bucket.last_refill = now;
    bucket.last_seen = now;

    if (access_count_ % 1024 == 0) {
      evict_stale_buckets (now);
    }
    if (bucket.tokens < 1.0) {
      return false;
    }
    bucket.tokens -= 1.0;
    return true;
  }

 private:
  void evict_stale_buckets (SteadyClock::time_point now) {
    const auto stale_after = std::chrono::minutes {10};
    for (auto iterator = buckets_.begin (); iterator != buckets_.end ();) {
      if (now - iterator->second.last_seen > stale_after) {
        iterator = buckets_.erase (iterator);
      } else {
        ++iterator;
      }
    }
  }

  std::mutex mutex_;
  std::unordered_map<std::string, BucketState> buckets_;
  double capacity_ {1.0};
  double refill_per_second_ {1.0};
  std::size_t access_count_ {0};
};

}  // namespace

web::Middleware make_rate_limiter_middleware (
    std::size_t create_limit_per_minute,
    std::size_t redirect_limit_per_minute) {
  auto create_limiter = std::make_shared<Limiter> (
      std::max<std::size_t> (1, create_limit_per_minute));
  auto redirect_limiter = std::make_shared<Limiter> (
      std::max<std::size_t> (1, redirect_limit_per_minute));

  return [create_limiter, redirect_limiter] (web::RequestHandler next) {
    return [next = std::move (next), create_limiter, redirect_limiter] (
               http::request<http::string_body>&& request,
               web::RequestContext context, web::RequestCompletion complete) {
      const std::string path = extract_path (request);
      const bool is_create =
          request.method () == http::verb::post && path == "/api/urls";
      const bool is_redirect = request.method () == http::verb::get &&
                               path.starts_with ("/") &&
                               !path.starts_with ("/api/");

      bool allowed = true;
      if (is_create) {
        allowed = create_limiter->allow (context.remote_address);
      } else if (is_redirect) {
        allowed = redirect_limiter->allow (context.remote_address);
      }

      if (!allowed) {
        complete (too_many_requests ());
        return;
      }
      next (std::move (request), std::move (context), std::move (complete));
    };
  };
}

}  // namespace shortener
