#include "account.h"

#include <stdexcept>
#include <limits>

Account::Account(const std::string& number, const std::string& clientNumber, int balance)
    : number(number), clientNumber(clientNumber), balance(balance) {
    if (number.empty() || clientNumber.empty() || balance < 0) {
        throw std::invalid_argument("Invalid account parameters");
    }
}

void Account::deposit(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Amount must be positive");
    }
    if (amount > std::numeric_limits<int>::max() - balance) {
        throw std::overflow_error("Balance limit exceeded");
    }
    balance += amount;
}

void Account::withdraw(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Amount must be positive");
    }
    if (amount > balance) {
        throw std::invalid_argument("Insufficient account balance");
    }
    balance -= amount;
}
