/** @file sqlite_store.cpp @brief reads and writes the sqlite tables */

#include "sqlite_store.h"
#include "sqlite_schema.h"
#include <sqlite3.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
unsigned long long operationNumber(const std::string& value) {
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("Invalid operation number in SQLite database");
    return std::stoull(value);
}

class Statement {
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt{nullptr, sqlite3_finalize};
    sqlite3* db;
public:
    Statement(sqlite3* db, const char* sql) : db(db) {
        sqlite3_stmt* raw = nullptr;
        const int status = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
        stmt.reset(raw);
        check(status);
    }
    void check(int status) const {
        if (status != SQLITE_OK) throw std::runtime_error(std::string("SQLite: ") + sqlite3_errmsg(db));
    }
    void bind(int index, const std::string& value) {
        if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::length_error("SQLite text value is too long");
        check(sqlite3_bind_text(stmt.get(), index, value.data(), static_cast<int>(value.size()), SQLITE_TRANSIENT));
    }
    void bind(int index, long long value) { check(sqlite3_bind_int64(stmt.get(), index, value)); }
    bool row() {
        const int status = sqlite3_step(stmt.get());
        if (status == SQLITE_ROW) return true;
        if (status == SQLITE_DONE) return false;
        check(status);
        return false;
    }
    void run() {
        if (row()) throw std::runtime_error("Unexpected row from SQLite write");
        check(sqlite3_reset(stmt.get()));
        check(sqlite3_clear_bindings(stmt.get()));
    }
    std::string text(int index) const {
        if (sqlite3_column_type(stmt.get(), index) != SQLITE_TEXT)
            throw std::runtime_error("Invalid text value in SQLite database");
        const auto* value = sqlite3_column_text(stmt.get(), index);
        if (!value) throw std::runtime_error("Cannot read SQLite text");
        return {reinterpret_cast<const char*>(value), static_cast<std::size_t>(sqlite3_column_bytes(stmt.get(), index))};
    }
    long long integer(int index) const {
        if (sqlite3_column_type(stmt.get(), index) != SQLITE_INTEGER)
            throw std::runtime_error("Invalid integer value in SQLite database");
        return sqlite3_column_int64(stmt.get(), index);
    }
    int modelInt(int index) const {
        const auto value = integer(index);
        if (value < 0 || value > std::numeric_limits<int>::max())
            throw std::runtime_error("Value is outside the ATM range");
        return static_cast<int>(value);
    }
};

void checkCash(const std::array<CashCassette, 3>& cash) {
    const auto value = 100LL * cash[0].getCount() + 500LL * cash[1].getCount() + 1000LL * cash[2].getCount();
    if (value > std::numeric_limits<int>::max()) throw std::runtime_error("Invalid cash total");
}

/// @brief reads a snapshot from the old text format when it exists
void importOldState(const std::string& path, Bank& bank, std::array<CashCassette, 3>& cash) {
    namespace fs = std::filesystem;
    fs::path old(path);
    old.replace_extension(".txt");
    if (old == fs::path(path)) return;
    if (!fs::exists(old)) old += ".bak";
    if (!fs::exists(old)) return;
    if (!fs::is_regular_file(old) || fs::file_size(old) > 10000000)
        throw std::runtime_error("Invalid legacy ATM file");
    std::ifstream input(old);
    std::string header;
    int version, a, b, c;
    if (!(input >> header >> version >> a >> b >> c) || header != "ATM_STATE" || version != 1)
        throw std::runtime_error("Cannot read legacy ATM file");
    cash = {CashCassette(100, a), CashCassette(500, b), CashCassette(1000, c)};
    checkCash(cash);
    bank = Bank::read(input);
}
}

struct SQLiteStore::Connection {
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db{nullptr, sqlite3_close};

    Connection(const std::string& path, bool create) {
        sqlite3* raw = nullptr;
        const int flags = SQLITE_OPEN_READWRITE | (create ? SQLITE_OPEN_CREATE : 0);
        const int status = sqlite3_open_v2(path.c_str(), &raw, flags, nullptr);
        db.reset(raw);
        if (status != SQLITE_OK)
            throw std::runtime_error(std::string("SQLite: ") + (raw ? sqlite3_errmsg(raw) : "cannot open database"));
        sqlite3_busy_timeout(raw, 300);
        exec("PRAGMA foreign_keys = ON");
    }
    void exec(const char* sql) {
        if (sqlite3_exec(db.get(), sql, nullptr, nullptr, nullptr) != SQLITE_OK)
            throw std::runtime_error(std::string("SQLite: ") + sqlite3_errmsg(db.get()));
    }
    void rollback() noexcept { sqlite3_exec(db.get(), "ROLLBACK", nullptr, nullptr, nullptr); }
    int schemaVersion() const {
        Statement read(db.get(), "PRAGMA user_version");
        if (!read.row()) throw std::runtime_error("Cannot read SQLite schema version");
        return read.modelInt(0);
    }
};

long long SQLiteStore::open(const std::string& path, Bank& bank, std::array<CashCassette, 3>& cash) {
    namespace fs = std::filesystem;
    const auto parent = fs::path(path).parent_path();
    if (!parent.empty()) fs::create_directories(parent);
    Connection db(path, true);
    db.exec("BEGIN IMMEDIATE");
    try {
        long long version = 0;
        const auto schema = db.schemaVersion();
        if (schema == 0) {
            Statement tables(db.db.get(), "SELECT name FROM sqlite_master LIMIT 1");
            if (tables.row()) throw std::runtime_error("This SQLite file does not belong to the ATM");
            importOldState(path, bank, cash);
            db.exec(sqliteSchema);
            write(db, bank, cash, version, 1);
        } else if (schema == 1) {
            version = load(db, bank, cash);
        } else {
            throw std::runtime_error("Unsupported ATM database version");
        }
        db.exec("COMMIT");
        return version;
    } catch (...) {
        db.rollback();
        throw;
    }
}

long long SQLiteStore::load(Connection& db, Bank& bank, std::array<CashCassette, 3>& cash) {
    Statement links(db.db.get(), "PRAGMA foreign_key_check");
    if (links.row()) throw std::runtime_error("Invalid links in ATM database");
    Statement metadata(db.db.get(), "SELECT revision, next_operation FROM metadata WHERE id = 1");
    if (!metadata.row()) throw std::runtime_error("Missing ATM database metadata");
    const auto revision = metadata.integer(0);
    Bank loaded(false);
    loaded.nextOperation = operationNumber(metadata.text(1));
    if (revision < 0 || loaded.nextOperation == 0) throw std::runtime_error("Invalid ATM database metadata");
    Statement client(db.db.get(), "SELECT number, name FROM clients ORDER BY length(number), number");
    while (client.row()) {
        const auto number = client.text(0);
        if (loaded.createClient(client.text(1)) != number) throw std::runtime_error("Invalid client number in SQLite");
    }
    Statement account(db.db.get(), "SELECT number, client_number, balance FROM accounts ORDER BY length(number), number");
    while (account.row()) {
        const auto number = account.text(0), owner = account.text(1);
        if (loaded.createAccount(owner) != number) throw std::runtime_error("Invalid account number in SQLite");
        loaded.accounts.back() = Account(number, owner, account.modelInt(2));
    }
    Statement card(db.db.get(), "SELECT number, account_number, pin, failed_attempts FROM cards ORDER BY length(number), number");
    while (card.row()) {
        const auto number = card.text(0), accountNumber = card.text(1), pin = card.text(2);
        if (loaded.issueCard(accountNumber, pin) != number) throw std::runtime_error("Invalid card number in SQLite");
        loaded.cards.back() = Card(number, accountNumber, pin, card.modelInt(3));
    }
    Statement history(db.db.get(), R"sql(
        SELECT number, account_number, card_number, type, amount, result, message, balance_after
        FROM operations ORDER BY length(number), number
    )sql");
    unsigned long long previous = 0;
    while (history.row()) {
        const auto id = operationNumber(history.text(0));
        if (id <= previous || id >= loaded.nextOperation) throw std::runtime_error("Invalid history number in SQLite");
        loaded.getAccount(history.text(1)).record(Operation(id, history.text(3), history.integer(4),
            history.text(5), history.text(6), history.text(2), history.modelInt(7)));
        previous = id;
    }
    for (const auto& accountEntry : loaded.accounts) {
        long long balance = accountEntry.getBalance();
        const auto& operations = accountEntry.getHistory();
        for (auto op = operations.rbegin(); op != operations.rend(); ++op) {
            if (op->getBalanceAfter() != balance) throw std::runtime_error("Invalid history balance in SQLite");
            if (op->getResult() == "Success") {
                balance += op->getType() == "Deposit" ? -op->getAmount() : op->getAmount();
                if (balance < 0 || balance > std::numeric_limits<int>::max())
                    throw std::runtime_error("Invalid history step in SQLite");
            }
        }
    }
    Statement cassettes(db.db.get(), "SELECT denomination, note_count FROM cassettes ORDER BY denomination");
    for (auto& cassette : cash) {
        if (!cassettes.row() || cassettes.modelInt(0) != cassette.getDenomination())
            throw std::runtime_error("Missing cassette in SQLite");
        cassette = CashCassette(cassette.getDenomination(), cassettes.modelInt(1));
    }
    if (cassettes.row()) throw std::runtime_error("Extra cassette in SQLite");
    checkCash(cash);
    bank = std::move(loaded);
    return revision;
}

long long SQLiteStore::save(const std::string& path, const Bank& bank,
                            const std::array<CashCassette, 3>& cash, long long version) {
    Connection db(path, false);
    db.exec("BEGIN IMMEDIATE");
    try {
        if (db.schemaVersion() != 1) throw std::runtime_error("Unsupported ATM database version");
        Statement current(db.db.get(), "SELECT revision, next_operation FROM metadata WHERE id = 1");
        if (!current.row() || current.integer(0) != version)
            throw std::runtime_error("ATM database was changed by another instance; restart the ATM");
        if (version == std::numeric_limits<long long>::max()) throw std::overflow_error("Database version limit reached");
        write(db, bank, cash, version + 1, operationNumber(current.text(1)));
        db.exec("COMMIT");
        return version + 1;
    } catch (...) {
        db.rollback();
        throw;
    }
}

void SQLiteStore::write(Connection& db, const Bank& bank, const std::array<CashCassette, 3>& cash,
                        long long version, unsigned long long firstNewOperation) {
    Statement client(db.db.get(), "INSERT OR IGNORE INTO clients VALUES (?, ?)");
    for (const auto& entry : bank.clients) {
        client.bind(1, entry.getNumber()); client.bind(2, entry.getName()); client.run();
    }
    Statement account(db.db.get(), R"sql(
        INSERT INTO accounts VALUES (?, ?, ?)
        ON CONFLICT(number) DO UPDATE SET balance = excluded.balance
    )sql");
    for (const auto& entry : bank.accounts) {
        account.bind(1, entry.getNumber()); account.bind(2, entry.getClientNumber());
        account.bind(3, entry.getBalance()); account.run();
    }
    Statement card(db.db.get(), R"sql(
        INSERT INTO cards VALUES (?, ?, ?, ?)
        ON CONFLICT(number) DO UPDATE SET failed_attempts = excluded.failed_attempts
    )sql");
    for (const auto& entry : bank.cards) {
        card.bind(1, entry.getNumber()); card.bind(2, entry.getAccountNumber());
        card.bind(3, entry.pin); card.bind(4, entry.failedAttempts); card.run();
    }
    Statement operation(db.db.get(), "INSERT INTO operations VALUES (?, ?, ?, ?, ?, ?, ?, ?)");
    for (const auto& entry : bank.accounts) {
        const auto& history = entry.getHistory();
        const auto first = std::lower_bound(history.begin(), history.end(), firstNewOperation,
            [](const Operation& op, unsigned long long number) { return op.getNumber() < number; });
        for (auto op = first; op != history.end(); ++op) {
            operation.bind(1, std::to_string(op->getNumber())); operation.bind(2, entry.getNumber());
            operation.bind(3, op->getCardNumber()); operation.bind(4, op->getType());
            operation.bind(5, op->getAmount()); operation.bind(6, op->getResult());
            operation.bind(7, op->getMessage()); operation.bind(8, op->getBalanceAfter());
            operation.run();
        }
    }
    Statement cassette(db.db.get(), "INSERT OR REPLACE INTO cassettes VALUES (?, ?)");
    for (const auto& entry : cash) {
        cassette.bind(1, entry.getDenomination()); cassette.bind(2, entry.getCount()); cassette.run();
    }
    Statement metadata(db.db.get(), "INSERT OR REPLACE INTO metadata VALUES (1, ?, ?)");
    metadata.bind(1, version); metadata.bind(2, std::to_string(bank.nextOperation)); metadata.run();
}
