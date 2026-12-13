#pragma once

#include "bank.h"
#include "cash_cassette.h"
#include <array>
#include <string>

/// @brief saves the bank and cash state in a local sqlite database
class SQLiteStore {
public:
    /// @brief loads sqlite data or creates a database from demo data or an old text file
    static long long open(const std::string& path, Bank& bank, std::array<CashCassette, 3>& cash);
    /// @brief saves the new data in one sql transaction and returns its version
    /// @throw std::runtime_error when the write fails or the database version has changed
    static long long save(const std::string& path, const Bank& bank,
                          const std::array<CashCassette, 3>& cash, long long version);

private:
    struct Connection;
    /// @brief reads the bank and cash from the database
    static long long load(Connection& db, Bank& bank, std::array<CashCassette, 3>& cash);
    /// @brief writes bank records, new operations and cash to the open transaction
    static void write(Connection& db, const Bank& bank, const std::array<CashCassette, 3>& cash,
                      long long version, unsigned long long firstNewOperation);
};
