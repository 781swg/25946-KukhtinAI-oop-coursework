#pragma once

#include "operation.h"
#include <string>
#include <vector>

/// @brief holds a client account with a balance and history
class Account {
private:
    std::string number;
    std::string clientNumber;
    int balance;
    std::vector<Operation> history;

public:
    Account(const std::string& number, const std::string& clientNumber, int balance = 0);
    const std::string& getNumber() const { return number; }
    const std::string& getClientNumber() const { return clientNumber; }
    int getBalance() const { return balance; }
    const std::vector<Operation>& getHistory() const { return history; }
    /// @brief adds an operation to the history if there is room
    void record(const Operation& operation) {
        if (history.size() >= 100000) throw std::overflow_error("Account history limit exceeded");
        history.push_back(operation);
    }
    /// @brief adds a positive amount without going over the balance limit
    void deposit(int amount);
    /// @brief takes a positive amount from the account if there is enough money
    void withdraw(int amount);
};
