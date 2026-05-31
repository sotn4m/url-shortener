#include "db/database.h"
#include "db/migrations.h"
#include "db/url_repository.h"

#include <cassert>
#include <cstdio>

int main () {
  const char* path = "./integration_tests.db";
  std::remove (path);

  shortener::Database database {path};
  shortener::run_migrations (database);
  shortener::UrlRepository repository {database};

  const auto created = repository.create ("https://example.com/path",
                                          std::nullopt, std::nullopt);
  assert (created.has_value ());
  assert (!created->short_code.empty ());

  const auto fetched = repository.get_by_code (created->short_code);
  assert (fetched.has_value ());
  assert (fetched->original_url == "https://example.com/path");

  assert (repository.increment_click (created->short_code));
  const auto clicked = repository.get_by_code (created->short_code);
  assert (clicked.has_value ());
  assert (clicked->clicks >= 1);

  assert (repository.update (
      created->short_code,
      std::optional<std::string> {"https://example.org/new"}, std::nullopt));
  const auto updated = repository.get_by_code (created->short_code);
  assert (updated.has_value ());
  assert (updated->original_url == "https://example.org/new");

  assert (repository.update (
      created->short_code, std::nullopt,
      std::optional<std::optional<std::string>> {
          std::optional<std::string> {"2030-01-01T00:00:00Z"}}));
  const auto with_expiry = repository.get_by_code (created->short_code);
  assert (with_expiry.has_value ());
  assert (with_expiry->expires_at.has_value ());

  // Omitted expires_at must keep existing expiry value.
  assert (repository.update (created->short_code, std::nullopt, std::nullopt));
  const auto still_with_expiry = repository.get_by_code (created->short_code);
  assert (still_with_expiry.has_value ());
  assert (still_with_expiry->expires_at.has_value ());

  const auto all = repository.list (1, 50);
  assert (!all.empty ());

  assert (repository.delete_by_code (created->short_code));
  assert (!repository.get_by_code (created->short_code).has_value ());

  std::remove (path);
  return 0;
}
