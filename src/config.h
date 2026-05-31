#pragma once

#include "ServerConfig.h"

#include <cstddef>
#include <string>

namespace shortener {

struct AppConfig {
  web::ServerConfig server;
  std::string base_url;
  std::string db_path;
  std::string api_key;
  std::size_t create_rate_limit_per_minute {60};
  std::size_t redirect_rate_limit_per_minute {600};
};

AppConfig load_config_from_env ();

}  // namespace shortener
