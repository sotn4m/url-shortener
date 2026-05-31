#pragma once

#include "HttpServer.h"
#include "RestRouter.h"
#include "WorkPool.h"
#include "config.h"
#include "db/database.h"
#include "db/url_repository.h"

#include <boost/asio.hpp>

#include <memory>

namespace shortener {

class App {
 public:
  explicit App (AppConfig config);
  int run ();

 private:
  AppConfig config_;
  boost::asio::io_context io_;
  web::WorkPool work_pool_;
  Database database_;
  UrlRepository repository_;
  web::RestRouter router_;
  web::RequestHandler request_handler_;
  std::unique_ptr<web::HttpServer> server_;
  std::chrono::steady_clock::time_point started_at_;
};

}  // namespace shortener
