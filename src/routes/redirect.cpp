#include "routes/redirect.h"

#include "Builder.h"
#include "Serialize.h"

#include <ctime>
#include <optional>

namespace shortener {

namespace {

std::optional<std::string> now_utc_iso8601 () {
  std::time_t now = std::time (nullptr);
  std::tm utc {};
  if (gmtime_r (&now, &utc) == nullptr) {
    return std::nullopt;
  }
  char buffer[32] = {0};
  if (std::strftime (buffer, sizeof (buffer), "%Y-%m-%dT%H:%M:%SZ", &utc) ==
      0) {
    return std::nullopt;
  }
  return std::string {buffer};
}

bool is_expired (const std::optional<std::string>& expires_at) {
  if (!expires_at.has_value ()) {
    return false;
  }
  const auto now = now_utc_iso8601 ();
  if (!now.has_value ()) {
    return false;
  }
  return *expires_at <= *now;
}

}  // namespace

void register_redirect_route (web::RestRouter& router,
                              UrlRepository& repository,
                              web::WorkPool& work_pool) {
  router.get_async ("/{code}", [&repository, &work_pool] (
                                   web::RestRequest&& request,
                                   web::RestCompletion complete) {
    const auto code = request.path_param ("code");
    if (!code.has_value ()) {
      complete (web::RestResponse::not_found ());
      return;
    }

    web::post_rest_work (
        work_pool,
        [&repository, code = *code] {
          const auto record = repository.get_by_code (code);
          if (!record.has_value () || !record->is_active ||
              is_expired (record->expires_at)) {
            const auto body = json::serialize (json::object (
                {{"error", "not_found"}, {"message", "Short URL not found"}}));
            return web::RestResponse::json (404, body);
          }

          repository.increment_click (code);
          return web::RestResponse::redirect (record->original_url, true);
        },
        std::move (complete));
  });
}

}  // namespace shortener
