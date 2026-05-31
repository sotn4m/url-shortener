#include "routes/health.h"

#include "Builder.h"
#include "Serialize.h"

namespace shortener {

void register_health_route (web::RestRouter& router,
                            Database& database,
                            web::WorkPool& work_pool,
                            std::chrono::steady_clock::time_point started_at) {
  router.get_async (
      "/api/health", [&database, &work_pool, started_at] (
                         web::RestRequest&&, web::RestCompletion complete) {
        web::post_rest_work (
            work_pool,
            [&database, started_at] {
              const auto uptime =
                  std::chrono::duration_cast<std::chrono::seconds> (
                      std::chrono::steady_clock::now () - started_at)
                      .count ();
              const auto body = json::serialize (json::object ({
                  {"status", "ok"},
                  {"database", database.ping () ? "ok" : "error"},
                  {"uptime_seconds", uptime},
                  {"version", "0.1.0"},
              }));
              return web::RestResponse::ok_json (body);
            },
            std::move (complete));
      });
}

}  // namespace shortener
