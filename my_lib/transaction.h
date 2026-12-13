#pragma once

#include "account.h"
#include "cash_cassette.h"
#include <array>

/// @brief defines the shared steps for a bank operation
class Transaction {
public:
    virtual ~Transaction() = default;
    virtual std::string getType() const = 0;
    virtual long long getAmount() const = 0;
    /// @brief checks the request and only changes data when it is confirmed
    virtual std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const = 0;
};

/// @brief adds confirmed notes to the account balance and cassettes
class DepositTransaction final : public Transaction {
private:
    std::array<int, 3> counts;
public:
    explicit DepositTransaction(const std::array<int, 3>& counts) : counts(counts) {}
    std::string getType() const override { return "Deposit"; }
    long long getAmount() const override;
    /// @brief checks the notes and adds them to the cash and account when confirmed
    std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const override;
};

/// @brief checks the withdrawal and picks notes for the exact amount
class WithdrawTransaction final : public Transaction {
private:
    int amount;
public:
    explicit WithdrawTransaction(int amount) : amount(amount) {}
    std::string getType() const override { return "Withdraw"; }
    long long getAmount() const override { return amount; }
    /// @brief checks the request and gives the exact notes after confirmation
    std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const override;
};
