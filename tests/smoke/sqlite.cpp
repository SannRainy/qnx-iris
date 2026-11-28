#include <cstdio>
#include <sqlite3.h>

int main() {
    sqlite3 *db = nullptr;
    sqlite3_stmt *query = nullptr;
    bool ok = sqlite3_open(":memory:", &db) == SQLITE_OK &&
              sqlite3_exec(db, "CREATE TABLE probe(n INTEGER); INSERT INTO probe VALUES(42);",
                           nullptr, nullptr, nullptr) == SQLITE_OK &&
              sqlite3_prepare_v2(db, "SELECT n FROM probe", -1, &query, nullptr) == SQLITE_OK &&
              sqlite3_step(query) == SQLITE_ROW && sqlite3_column_int(query, 0) == 42;
    if (!ok) {
        std::fprintf(stderr, "SQLite probe failed: %s\n", sqlite3_errmsg(db));
    }
    sqlite3_finalize(query);
    sqlite3_close(db);
    if (ok) {
        std::printf("SQLite %s: write/read OK\n", sqlite3_libversion());
    }
    return ok ? 0 : 1;
}
