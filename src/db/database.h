#pragma once

#include <sqlite3.h>

#include <string>

namespace shortener {

class Database {
 public:
  explicit Database (std::string db_path);
  ~Database ();

  Database (const Database&) = delete;
  Database& operator= (const Database&) = delete;

  [[nodiscard]] sqlite3* handle () noexcept { return db_; }
  [[nodiscard]] const std::string& db_path () const noexcept {
    return db_path_;
  }
  [[nodiscard]] bool ping () const;

  void exec (const char* sql) const;

 private:
  sqlite3* db_ {nullptr};
  std::string db_path_;
};

}  // namespace shortener
