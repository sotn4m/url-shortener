#include "db/database.h"
#include "db/migrations.h"

#include <cassert>
#include <cstdio>

int main () {
  const char* path = "./migrations_tests.db";
  std::remove (path);
  shortener::Database database {path};
  shortener::run_migrations (database);
  shortener::run_migrations (database);
  assert (database.ping ());
  std::remove (path);
  return 0;
}
