#pragma once

#include "operation.h"
#include <string>
#include <vector>

/** @brief Счёт клиента: целочисленный баланс и журнал результатов операций. */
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
    void record(const Operation& operation) {
        if (history.size() >= 100000) throw std::overflow_error("Account history limit exceeded");
        history.push_back(operation);
    }
    void deposit(int amount);
    void withdraw(int amount);
};
