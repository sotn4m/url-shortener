#include "config.h"

#include <charconv>
#include <cstdlib>
#include <stdexcept>
#include <string_view>

namespace shortener {

namespace {

std::string get_env_or_default (const char* name, std::string default_value) {
  if (const char* value = std::getenv (name)) {
    return value;
  }
  return default_value;
}

std::string get_required_env (const char* name) {
  if (const char* value = std::getenv (name)) {
    if (std::string_view {value}.empty ()) {
      throw std::invalid_argument (std::string {name} + " must not be empty");
    }
    return value;
  }
  throw std::invalid_argument (std::string {name} + " is required");
}

std::size_t parse_size_t_env (const char* name, std::size_t default_value) {
  if (const char* value = std::getenv (name)) {
    std::size_t parsed = 0;
    const std::string_view view {value};
    const auto [ptr, ec] =
        std::from_chars (view.data (), view.data () + view.size (), parsed);
    if (ec != std::errc {} || ptr != view.data () + view.size ()) {
      throw std::invalid_argument (std::string {"Invalid numeric value for "} +
                                   name);
    }
    return parsed;
  }
  return default_value;
}

}  // namespace

AppConfig load_config_from_env () {
  AppConfig config;
  config.server.host = get_env_or_default ("URL_SHORTENER_HOST", "0.0.0.0");
  config.server.port = get_env_or_default ("URL_SHORTENER_PORT", "8080");
  config.server.max_active_sessions =
      parse_size_t_env ("URL_SHORTENER_MAX_ACTIVE_SESSIONS", 1000);
  config.server.max_body_bytes =
      parse_size_t_env ("URL_SHORTENER_MAX_BODY", 1U << 20U);
  config.server.max_header_bytes =
      parse_size_t_env ("URL_SHORTENER_MAX_HEADER_BYTES", 5U * 1024U);

  config.base_url =
      get_env_or_default ("URL_SHORTENER_BASE_URL", "http://localhost:8080");
  config.db_path =
      get_env_or_default ("URL_SHORTENER_DB_PATH", "./data/urls.db");
  config.api_key = get_required_env ("URL_SHORTENER_API_KEY");
  if (config.api_key == "change-me" || config.api_key.size () < 16) {
    throw std::invalid_argument (
        "URL_SHORTENER_API_KEY is too weak; provide at least 16 characters");
  }
  config.create_rate_limit_per_minute =
      parse_size_t_env ("URL_SHORTENER_RATE_LIMIT_PER_MINUTE", 60);
  config.redirect_rate_limit_per_minute =
      parse_size_t_env ("URL_SHORTENER_REDIRECT_RATE_LIMIT_PER_MINUTE", 600);

  validate_server_config (config.server);
  return config;
}

}  // namespace shortener
