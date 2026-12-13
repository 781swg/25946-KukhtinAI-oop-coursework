#pragma once

#include <stdexcept>
#include <string>

/// @brief links a client card to an account and tracks failed pin tries
class Card {
    friend class SQLiteStore;
private:
    std::string number;
    std::string accountNumber;
    std::string pin;
    int failedAttempts;

public:
    Card(const std::string& number, const std::string& accountNumber = "0001",
         const std::string& pin = "1234", int failedAttempts = 0)
        : number(number), accountNumber(accountNumber), pin(pin), failedAttempts(failedAttempts) {
        if (number.empty() || accountNumber.empty() || pin.size() != 4 ||
            pin.find_first_not_of("0123456789") != std::string::npos ||
            failedAttempts < 0 || failedAttempts > 3) {
            throw std::invalid_argument("Invalid card: PIN must contain four digits");
        }
    }
    const std::string& getNumber() const { return number; }
    const std::string& getAccountNumber() const { return accountNumber; }
    bool isBlocked() const { return failedAttempts == 3; }
    int getRemainingAttempts() const { return 3 - failedAttempts; }
    /// @brief checks the pin and resets the failed count after a succesful login
    bool login(const std::string& enteredPin) {
        if (isBlocked()) return false;
        if (pin != enteredPin) { ++failedAttempts; return false; }
        failedAttempts = 0;
        return true;
    }
};
