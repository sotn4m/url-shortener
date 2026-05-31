#include "db/url_repository.h"

#include "core/short_code.h"

#include <atomic>
#include <stdexcept>

namespace shortener {

namespace {

std::string column_text (sqlite3_stmt* statement, int index) {
  const unsigned char* text = sqlite3_column_text (statement, index);
  if (text == nullptr) {
    return {};
  }
  return reinterpret_cast<const char*> (text);
}

std::string make_temporary_code () {
  static std::atomic<std::uint64_t> counter {0};
  return "__pending_" +
         std::to_string (counter.fetch_add (1, std::memory_order_relaxed));
}

}  // namespace

UrlRepository::UrlRepository (Database& database) : database_ (database) {}

std::optional<UrlRecord> UrlRepository::create (
    const std::string& original_url,
    const std::optional<std::string>& custom_code,
    const std::optional<std::string>& expires_at) {
  sqlite3* db = database_.handle ();
  database_.exec ("BEGIN IMMEDIATE TRANSACTION;");
  try {
    sqlite3_stmt* insert_stmt = nullptr;
    const char* insert_sql =
        "INSERT INTO urls(short_code, original_url, expires_at) VALUES (?, ?, "
        "?);";
    if (sqlite3_prepare_v2 (db, insert_sql, -1, &insert_stmt, nullptr) !=
        SQLITE_OK) {
      throw std::runtime_error ("prepare failed for insert");
    }

    const std::string initial_code =
        custom_code.has_value () ? *custom_code : make_temporary_code ();
    sqlite3_bind_text (insert_stmt, 1, initial_code.c_str (), -1,
                       SQLITE_TRANSIENT);
    sqlite3_bind_text (insert_stmt, 2, original_url.c_str (), -1,
                       SQLITE_TRANSIENT);
    if (expires_at.has_value ()) {
      sqlite3_bind_text (insert_stmt, 3, expires_at->c_str (), -1,
                         SQLITE_TRANSIENT);
    } else {
      sqlite3_bind_null (insert_stmt, 3);
    }

    if (sqlite3_step (insert_stmt) != SQLITE_DONE) {
      sqlite3_finalize (insert_stmt);
      database_.exec ("ROLLBACK;");
      return std::nullopt;
    }
    sqlite3_finalize (insert_stmt);

    const auto id = sqlite3_last_insert_rowid (db);
    std::string short_code = initial_code;
    if (!custom_code.has_value ()) {
      const auto generated = generate_code_from_id (id);
      if (!generated.has_value ()) {
        throw std::runtime_error ("failed to generate short code");
      }
      short_code = *generated;
      sqlite3_stmt* update_code_stmt = nullptr;
      if (sqlite3_prepare_v2 (db,
                              "UPDATE urls SET short_code = ? WHERE id = ?;",
                              -1, &update_code_stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error ("prepare failed for code update");
      }
      sqlite3_bind_text (update_code_stmt, 1, short_code.c_str (), -1,
                         SQLITE_TRANSIENT);
      sqlite3_bind_int64 (update_code_stmt, 2, id);
      if (sqlite3_step (update_code_stmt) != SQLITE_DONE) {
        sqlite3_finalize (update_code_stmt);
        throw std::runtime_error ("code update failed");
      }
      sqlite3_finalize (update_code_stmt);
    }

    database_.exec ("COMMIT;");
    return get_by_code (short_code);
  } catch (...) {
    database_.exec ("ROLLBACK;");
    throw;
  }
}

std::optional<UrlRecord> UrlRepository::get_by_code (
    const std::string& short_code) {
  sqlite3_stmt* statement = nullptr;
  const char* sql =
      "SELECT id, short_code, original_url, clicks, created_at, updated_at, "
      "expires_at, is_active "
      "FROM urls WHERE short_code = ? LIMIT 1;";
  if (sqlite3_prepare_v2 (database_.handle (), sql, -1, &statement, nullptr) !=
      SQLITE_OK) {
    throw std::runtime_error ("prepare failed for get_by_code");
  }
  sqlite3_bind_text (statement, 1, short_code.c_str (), -1, SQLITE_TRANSIENT);
  auto result = fetch_single (statement);
  sqlite3_finalize (statement);
  return result;
}

bool UrlRepository::increment_click (const std::string& short_code) {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2 (database_.handle (),
                          "UPDATE urls SET clicks = clicks + 1, updated_at = "
                          "strftime('%Y-%m-%dT%H:%M:%SZ','now') "
                          "WHERE short_code = ?;",
                          -1, &statement, nullptr) != SQLITE_OK) {
    throw std::runtime_error ("prepare failed for increment");
  }
  sqlite3_bind_text (statement, 1, short_code.c_str (), -1, SQLITE_TRANSIENT);
  const bool ok = sqlite3_step (statement) == SQLITE_DONE &&
                  sqlite3_changes (database_.handle ()) > 0;
  sqlite3_finalize (statement);
  return ok;
}

bool UrlRepository::update (
    const std::string& short_code,
    const std::optional<std::string>& original_url,
    const std::optional<std::optional<std::string>>& expires_at) {
  sqlite3_stmt* statement = nullptr;
  std::string sql =
      "UPDATE urls SET updated_at = strftime('%Y-%m-%dT%H:%M:%SZ','now')";
  if (original_url.has_value ()) {
    sql += ", original_url = ?";
  }
  if (expires_at.has_value ()) {
    sql += ", expires_at = ?";
  }
  sql += " WHERE short_code = ?;";

  if (sqlite3_prepare_v2 (database_.handle (), sql.c_str (), -1, &statement,
                          nullptr) != SQLITE_OK) {
    throw std::runtime_error ("prepare failed for update");
  }

  int bind_index = 1;
  if (original_url.has_value ()) {
    sqlite3_bind_text (statement, bind_index++, original_url->c_str (), -1,
                       SQLITE_TRANSIENT);
  }

  if (expires_at.has_value ()) {
    if (expires_at->has_value ()) {
      sqlite3_bind_text (statement, bind_index++, expires_at->value ().c_str (),
                         -1, SQLITE_TRANSIENT);
    } else {
      sqlite3_bind_null (statement, bind_index++);
    }
  }
  sqlite3_bind_text (statement, bind_index, short_code.c_str (), -1,
                     SQLITE_TRANSIENT);

  const bool ok = sqlite3_step (statement) == SQLITE_DONE &&
                  sqlite3_changes (database_.handle ()) > 0;
  sqlite3_finalize (statement);
  return ok;
}

bool UrlRepository::delete_by_code (const std::string& short_code) {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2 (database_.handle (),
                          "DELETE FROM urls WHERE short_code = ?;", -1,
                          &statement, nullptr) != SQLITE_OK) {
    throw std::runtime_error ("prepare failed for delete");
  }
  sqlite3_bind_text (statement, 1, short_code.c_str (), -1, SQLITE_TRANSIENT);
  const bool ok = sqlite3_step (statement) == SQLITE_DONE &&
                  sqlite3_changes (database_.handle ()) > 0;
  sqlite3_finalize (statement);
  return ok;
}

std::vector<UrlRecord> UrlRepository::list (int page, int per_page) {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2 (
          database_.handle (),
          "SELECT id, short_code, original_url, clicks, created_at, "
          "updated_at, expires_at, is_active "
          "FROM urls ORDER BY created_at DESC LIMIT ? OFFSET ?;",
          -1, &statement, nullptr) != SQLITE_OK) {
    throw std::runtime_error ("prepare failed for list");
  }

  const int offset = (page - 1) * per_page;
  sqlite3_bind_int (statement, 1, per_page);
  sqlite3_bind_int (statement, 2, offset);

  std::vector<UrlRecord> records;
  while (sqlite3_step (statement) == SQLITE_ROW) {
    UrlRecord record;
    record.id = sqlite3_column_int64 (statement, 0);
    record.short_code = column_text (statement, 1);
    record.original_url = column_text (statement, 2);
    record.clicks = sqlite3_column_int64 (statement, 3);
    record.created_at = column_text (statement, 4);
    record.updated_at = column_text (statement, 5);
    if (sqlite3_column_type (statement, 6) != SQLITE_NULL) {
      record.expires_at = column_text (statement, 6);
    }
    record.is_active = sqlite3_column_int (statement, 7) != 0;
    records.push_back (std::move (record));
  }
  sqlite3_finalize (statement);
  return records;
}

std::int64_t UrlRepository::total_count () {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2 (database_.handle (), "SELECT COUNT(*) FROM urls;", -1,
                          &statement, nullptr) != SQLITE_OK) {
    throw std::runtime_error ("prepare failed for total_count");
  }
  std::int64_t total = 0;
  if (sqlite3_step (statement) == SQLITE_ROW) {
    total = sqlite3_column_int64 (statement, 0);
  }
  sqlite3_finalize (statement);
  return total;
}

std::optional<UrlRecord> UrlRepository::fetch_single (sqlite3_stmt* statement) {
  if (sqlite3_step (statement) != SQLITE_ROW) {
    return std::nullopt;
  }

  UrlRecord record;
  record.id = sqlite3_column_int64 (statement, 0);
  record.short_code = column_text (statement, 1);
  record.original_url = column_text (statement, 2);
  record.clicks = sqlite3_column_int64 (statement, 3);
  record.created_at = column_text (statement, 4);
  record.updated_at = column_text (statement, 5);
  if (sqlite3_column_type (statement, 6) != SQLITE_NULL) {
    record.expires_at = column_text (statement, 6);
  }
  record.is_active = sqlite3_column_int (statement, 7) != 0;
  return record;
}

}  // namespace shortener
