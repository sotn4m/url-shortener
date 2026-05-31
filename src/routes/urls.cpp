#include "routes/urls.h"

#include "Builder.h"
#include "Parse.h"
#include "Serialize.h"
#include "WorkPool.h"
#include "core/url_validator.h"

#include <algorithm>
#include <optional>

namespace shortener {

namespace {

web::RestResponse error_json (int status,
                              std::string_view error,
                              std::string_view message) {
  return web::RestResponse::json (
      status, json::serialize (
                  json::object ({{"error", error}, {"message", message}})));
}

json::Value to_json (const UrlRecord& record, const std::string& base_url) {
  const std::string full_short_url = base_url + "/" + record.short_code;
  const json::Value expires = record.expires_at.has_value ()
                                  ? json::Value {*record.expires_at}
                                  : json::Value {json::Null {}};
  return json::object ({
      {"id", record.id},
      {"short_code", record.short_code},
      {"short_url", full_short_url},
      {"original_url", record.original_url},
      {"clicks", record.clicks},
      {"created_at", record.created_at},
      {"updated_at", record.updated_at},
      {"expires_at", expires},
      {"is_active", record.is_active},
  });
}

std::optional<std::string> read_string_field (const json::Value& value,
                                              std::string_view field) {
  const auto* field_value = value.get (field);
  if (field_value == nullptr || field_value->is_null ()) {
    return std::nullopt;
  }
  const auto as_string = field_value->as_string ();
  if (!as_string.has_value ()) {
    return std::nullopt;
  }
  return std::string {*as_string};
}

int parse_positive_int (const std::optional<std::string>& value,
                        int default_value) {
  if (!value.has_value ()) {
    return default_value;
  }
  try {
    const int parsed = std::stoi (*value);
    return parsed > 0 ? parsed : default_value;
  } catch (...) {
    return default_value;
  }
}

}  // namespace

void register_url_routes (web::RestRouter& router,
                          UrlRepository& repository,
                          web::WorkPool& work_pool,
                          const std::string& base_url) {
  router.post_async ("/api/urls", [&repository, &work_pool, &base_url] (
                                      web::RestRequest&& request,
                                      web::RestCompletion complete) {
    const auto parsed = json::parse (request.body ());
    if (!parsed.has_value ()) {
      complete (
          error_json (400, "invalid_json", "Request body must be valid JSON"));
      return;
    }

    const auto url = read_string_field (*parsed, "url");
    if (!url.has_value () || !is_valid_http_url (*url)) {
      complete (error_json (400, "invalid_url",
                            "Field 'url' must be a valid HTTP(S) URL"));
      return;
    }

    const auto custom_code = read_string_field (*parsed, "custom_code");
    if (custom_code.has_value () && (!is_valid_short_code (*custom_code) ||
                                     is_reserved_short_code (*custom_code))) {
      complete (error_json (400, "invalid_code", "Invalid custom short code"));
      return;
    }

    const auto expires_at = read_string_field (*parsed, "expires_at");
    web::post_rest_work (
        work_pool,
        [&repository, &base_url, url = *url, custom_code, expires_at] {
          const auto created = repository.create (url, custom_code, expires_at);
          if (!created.has_value ()) {
            return error_json (409, "conflict", "Short code is already taken");
          }
          return web::RestResponse::json (
              201, json::serialize (to_json (*created, base_url)));
        },
        std::move (complete));
  });

  router.get_async ("/api/urls/{code}", [&repository, &work_pool, &base_url] (
                                            web::RestRequest&& request,
                                            web::RestCompletion complete) {
    const auto code = request.path_param ("code");
    if (!code.has_value ()) {
      complete (error_json (404, "not_found", "URL not found"));
      return;
    }

    web::post_rest_work (
        work_pool,
        [&repository, &base_url, code = *code] {
          const auto record = repository.get_by_code (code);
          if (!record.has_value ()) {
            return error_json (404, "not_found", "URL not found");
          }
          return web::RestResponse::ok_json (
              json::serialize (to_json (*record, base_url)));
        },
        std::move (complete));
  });

  router.patch_async ("/api/urls/{code}", [&repository, &work_pool, &base_url] (
                                              web::RestRequest&& request,
                                              web::RestCompletion complete) {
    const auto code = request.path_param ("code");
    if (!code.has_value ()) {
      complete (error_json (404, "not_found", "URL not found"));
      return;
    }

    const auto parsed = json::parse (request.body ());
    if (!parsed.has_value ()) {
      complete (
          error_json (400, "invalid_json", "Request body must be valid JSON"));
      return;
    }

    std::optional<std::string> updated_url;
    if (const auto* url_field = parsed->get ("url"); url_field != nullptr) {
      const auto url_value = url_field->as_string ();
      if (!url_value.has_value ()) {
        complete (
            error_json (400, "invalid_url", "Field 'url' must be a string"));
        return;
      }
      updated_url = std::string {*url_value};
      if (!is_valid_http_url (*updated_url)) {
        complete (error_json (400, "invalid_url",
                              "Field 'url' must be a valid HTTP(S) URL"));
        return;
      }
    }

    std::optional<std::optional<std::string>> expires_at_update;
    if (const auto* expires_field = parsed->get ("expires_at");
        expires_field != nullptr) {
      if (expires_field->is_null ()) {
        expires_at_update = std::optional<std::string> {};
      } else {
        const auto expires_value = expires_field->as_string ();
        if (!expires_value.has_value ()) {
          complete (error_json (400, "invalid_expires_at",
                                "Field 'expires_at' must be string or null"));
          return;
        }
        expires_at_update =
            std::optional<std::string> {std::string {*expires_value}};
      }
    }

    web::post_rest_work (
        work_pool,
        [&repository, &base_url, code = *code, updated_url, expires_at_update] {
          if (!repository.update (code, updated_url, expires_at_update)) {
            return error_json (404, "not_found", "URL not found");
          }
          const auto record = repository.get_by_code (code);
          if (!record.has_value ()) {
            return error_json (404, "not_found", "URL not found");
          }
          return web::RestResponse::ok_json (
              json::serialize (to_json (*record, base_url)));
        },
        std::move (complete));
  });

  router.delete_async ("/api/urls/{code}", [&repository, &work_pool] (
                                               web::RestRequest&& request,
                                               web::RestCompletion complete) {
    const auto code = request.path_param ("code");
    if (!code.has_value ()) {
      complete (error_json (404, "not_found", "URL not found"));
      return;
    }

    web::post_rest_work (
        work_pool,
        [&repository, code = *code] {
          if (!repository.delete_by_code (code)) {
            return error_json (404, "not_found", "URL not found");
          }
          return web::RestResponse {204};
        },
        std::move (complete));
  });

  router.get_async ("/api/urls", [&repository, &work_pool, &base_url] (
                                     web::RestRequest&& request,
                                     web::RestCompletion complete) {
    const int page = parse_positive_int (request.query_param ("page"), 1);
    const int per_page = std::clamp (
        parse_positive_int (request.query_param ("per_page"), 50), 1, 100);

    web::post_rest_work (
        work_pool,
        [&repository, &base_url, page, per_page] {
          const auto records = repository.list (page, per_page);
          json::Value::Array urls;
          urls.reserve (records.size ());
          for (const auto& record : records) {
            urls.push_back (to_json (record, base_url));
          }

          const auto body = json::serialize (json::object ({
              {"urls", json::Value {std::move (urls)}},
              {"total", repository.total_count ()},
              {"page", page},
              {"per_page", per_page},
          }));
          return web::RestResponse::ok_json (body);
        },
        std::move (complete));
  });
}

}  // namespace shortener
