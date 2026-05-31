#pragma once

#include "db/database.h"
#include "models/url.h"

#include <optional>
#include <string>
#include <vector>

namespace shortener {

class UrlRepository {
 public:
  explicit UrlRepository (Database& database);

  std::optional<UrlRecord> create (
      const std::string& original_url,
      const std::optional<std::string>& custom_code,
      const std::optional<std::string>& expires_at);
  std::optional<UrlRecord> get_by_code (const std::string& short_code);
  bool increment_click (const std::string& short_code);
  bool update (const std::string& short_code,
               const std::optional<std::string>& original_url,
               const std::optional<std::optional<std::string>>& expires_at);
  bool delete_by_code (const std::string& short_code);
  std::vector<UrlRecord> list (int page, int per_page);
  std::int64_t total_count ();

 private:
  std::optional<UrlRecord> fetch_single (sqlite3_stmt* statement);

  Database& database_;
};

}  // namespace shortener
