#pragma once
#include "analysis.hpp"
#include <sqlite3.h>
#include <stdexcept>
#include <string_view>

namespace iris::analysis {
class Database {
  public:
    explicit Database(const fs::path &path, int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE) {
        if (sqlite3_open_v2(path.c_str(), &db, flags, nullptr) != SQLITE_OK) {
            std::string why = sqlite3_errmsg(db);
            sqlite3_close(db);
            throw std::runtime_error(why);
        }
        sqlite3_busy_timeout(db, 1000);
    }
    ~Database() { sqlite3_close(db); }
    Database(const Database &) = delete;
    void exec(const char *sql) {
        if (sqlite3_exec(db, sql, nullptr, nullptr, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db));
    }
    sqlite3 *db = nullptr;
};

class Statement {
  public:
    Statement(Database &connection, const char *sql) : db(connection.db) {
        check(sqlite3_prepare_v2(db, sql, -1, &s, nullptr));
    }
    ~Statement() { sqlite3_finalize(s); }
    Statement(const Statement &) = delete;
    void bind(int i, std::string_view v) {
        check(sqlite3_bind_text(s, i, v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT));
    }
    void bind(int i, Maybe v) { check(v ? sqlite3_bind_int64(s, i, *v) : sqlite3_bind_null(s, i)); }
    bool row() {
        int rc = sqlite3_step(s);
        if (rc == SQLITE_ROW) return true;
        if (rc != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
        return false;
    }
    void insert() {
        row();
        check(sqlite3_reset(s));
    }
    std::string text(int i) {
        auto *p = sqlite3_column_text(s, i);
        return p ? std::string(reinterpret_cast<const char *>(p), sqlite3_column_bytes(s, i)) : "";
    }
    Number number(int i) { return sqlite3_column_int64(s, i); }

  private:
    void check(int rc) {
        if (rc != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
    }
    sqlite3 *db;
    sqlite3_stmt *s = nullptr;
};
} // namespace iris::analysis
