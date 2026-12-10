#pragma once

#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <string>

/** @brief Учебная карта: один счёт, PIN и независимый счётчик ошибок. */
class Card {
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
    bool login(const std::string& enteredPin) {
        if (isBlocked()) return false;
        if (pin != enteredPin) { ++failedAttempts; return false; }
        failedAttempts = 0;
        return true;
    }
    void write(std::ostream& out) const {
        out << std::quoted(number) << ' ' << std::quoted(accountNumber) << ' '
            << std::quoted(pin) << ' ' << failedAttempts << '\n';
    }
};
