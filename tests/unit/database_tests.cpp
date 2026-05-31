#include "db/database.h"

#include <cassert>
#include <cstdio>

int main () {
  const char* path = "./database_tests.db";
  std::remove (path);
  shortener::Database database {path};
  assert (database.ping ());
  database.exec (
      "CREATE TABLE IF NOT EXISTS test_table(id INTEGER PRIMARY KEY);");
  std::remove (path);
  return 0;
}
