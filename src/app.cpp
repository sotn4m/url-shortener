#include "app.h"

#include "CorsConfig.h"
#include "Middleware.h"
#include "db/migrations.h"
#include "middleware/auth.h"
#include "middleware/rate_limiter.h"
#include "middleware/request_logger.h"
#include "routes/health.h"
#include "routes/redirect.h"
#include "routes/urls.h"

#include <boost/asio/signal_set.hpp>

#include <utility>

namespace shortener {

App::App (AppConfig config)
    : config_ (std::move (config)),
      io_ (),
      work_pool_ (0, 1024),
      database_ (config_.db_path),
      repository_ (database_),
      router_ (),
      started_at_ (std::chrono::steady_clock::now ()) {
  run_migrations (database_);

  web::CorsConfig cors;
  cors.enabled = true;
  cors.allowed_origins = {"*"};
  cors.allow_methods = "GET, POST, PATCH, DELETE, OPTIONS";
  cors.allow_headers = "Authorization, Content-Type";
  router_.set_cors (std::move (cors));

  register_health_route (router_, database_, work_pool_, started_at_);
  register_url_routes (router_, repository_, work_pool_, config_.base_url);
  register_redirect_route (router_, repository_, work_pool_);

  request_handler_ = web::chain_middleware (
      {make_request_logger_middleware (),
       make_rate_limiter_middleware (config_.create_rate_limit_per_minute,
                                     config_.redirect_rate_limit_per_minute),
       make_auth_middleware (config_.api_key)},
      router_.request_handler ());

  server_ = std::make_unique<web::HttpServer> (
      io_.get_executor (), std::move (config_.server), request_handler_);
}

int App::run () {
  boost::asio::signal_set signals (io_, SIGINT, SIGTERM);
  signals.async_wait ([this] (const boost::system::error_code& ec, int) {
    if (ec) {
      return;
    }
    server_->stop ();
    (void)server_->wait_for_sessions (std::chrono::seconds {10});
    work_pool_.stop ();
    io_.stop ();
  });

  server_->start ();
  io_.run ();
  return 0;
}

}  // namespace shortener
