#include "db/migrations.h"

namespace shortener {

void run_migrations (Database& database) {
  database.exec (
      "CREATE TABLE IF NOT EXISTS schema_version (version INTEGER PRIMARY "
      "KEY);");
  database.exec (
      "INSERT INTO schema_version(version) "
      "SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM schema_version);");
  database.exec (
      "DELETE FROM schema_version "
      "WHERE rowid NOT IN (SELECT rowid FROM schema_version ORDER BY version "
      "DESC LIMIT 1);");

  database.exec (
      "CREATE TABLE IF NOT EXISTS urls ("
      "id INTEGER PRIMARY KEY AUTOINCREMENT,"
      "short_code TEXT NOT NULL UNIQUE,"
      "original_url TEXT NOT NULL,"
      "clicks INTEGER NOT NULL DEFAULT 0,"
      "created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ','now')),"
      "updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ','now')),"
      "expires_at TEXT,"
      "is_active INTEGER NOT NULL DEFAULT 1"
      ");");
  database.exec (
      "CREATE INDEX IF NOT EXISTS idx_urls_short_code ON urls(short_code);");
  database.exec (
      "CREATE INDEX IF NOT EXISTS idx_urls_created_at ON urls(created_at);");

  database.exec (
      "UPDATE schema_version SET version = CASE WHEN version < 1 THEN 1 ELSE "
      "version END;");
}

}  // namespace shortener
