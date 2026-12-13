#pragma once

#include <filesystem>
#include <memory>
#include <sqlite3.h>
#include <stdexcept>

inline void runSql(const std::filesystem::path& path, const char* sql) {
    sqlite3* raw = nullptr;
    const auto status = sqlite3_open_v2(path.string().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    if (status != SQLITE_OK || sqlite3_exec(db.get(), sql, nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error(db ? sqlite3_errmsg(db.get()) : "Cannot open test database");
}

inline void blockDatabaseWrites(const std::filesystem::path& path) {
    runSql(path, R"sql(
        CREATE TRIGGER stop_save BEFORE INSERT ON metadata
        BEGIN SELECT RAISE(ABORT, 'test write failure'); END
    )sql");
}
