#include "db/database.h"

#include <stdexcept>

namespace shortener {

Database::Database (std::string db_path) : db_path_ (std::move (db_path)) {
  if (sqlite3_open (db_path_.c_str (), &db_) != SQLITE_OK) {
    const std::string message =
        db_ != nullptr ? sqlite3_errmsg (db_) : "sqlite open failed";
    if (db_ != nullptr) {
      sqlite3_close (db_);
      db_ = nullptr;
    }
    throw std::runtime_error ("Failed to open database: " + message);
  }

  exec ("PRAGMA journal_mode=WAL;");
  exec ("PRAGMA synchronous=NORMAL;");
  exec ("PRAGMA foreign_keys=ON;");
}

Database::~Database () {
  if (db_ != nullptr) {
    sqlite3_close (db_);
    db_ = nullptr;
  }
}

bool Database::ping () const {
  sqlite3_stmt* statement = nullptr;
  if (sqlite3_prepare_v2 (db_, "SELECT 1;", -1, &statement, nullptr) !=
      SQLITE_OK) {
    return false;
  }
  const int rc = sqlite3_step (statement);
  sqlite3_finalize (statement);
  return rc == SQLITE_ROW;
}

void Database::exec (const char* sql) const {
  char* error_message = nullptr;
  if (sqlite3_exec (db_, sql, nullptr, nullptr, &error_message) != SQLITE_OK) {
    const std::string message =
        error_message != nullptr ? error_message : "unknown sqlite error";
    if (error_message != nullptr) {
      sqlite3_free (error_message);
    }
    throw std::runtime_error ("SQLite exec failed: " + message);
  }
}

}  // namespace shortener
