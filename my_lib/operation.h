#pragma once

#include <sstream>
#include <limits>
#include <stdexcept>
#include <string>

/// @brief keeps the result and receipt data for one bank operation
class Operation {
private:
    unsigned long long number;
    std::string type;
    long long amount;
    std::string result;
    std::string message;
    std::string cardNumber;
    int balanceAfter;

public:
    Operation(unsigned long long number, const std::string& type, long long amount,
              const std::string& result, const std::string& message,
              const std::string& cardNumber, int balanceAfter)
        : number(number), type(type), amount(amount), result(result), message(message),
          cardNumber(cardNumber), balanceAfter(balanceAfter) {
        if (number == 0 || (type != "Deposit" && type != "Withdraw") ||
            (result != "Success" && result != "Rejected" && result != "Cancelled") ||
            balanceAfter < 0 || cardNumber.empty() || (result == "Success" && (amount <= 0 || amount > std::numeric_limits<int>::max()))) {
            throw std::invalid_argument("Invalid operation record");
        }
    }
    unsigned long long getNumber() const { return number; }
    const std::string& getType() const { return type; }
    long long getAmount() const { return amount; }
    const std::string& getResult() const { return result; }
    const std::string& getMessage() const { return message; }
    const std::string& getCardNumber() const { return cardNumber; }
    int getBalanceAfter() const { return balanceAfter; }
    /// @brief makes a text receipt and shows only the last digits of the card number
    std::string receipt() const {
        std::ostringstream out;
        out << "ATM RECEIPT #" << number << "\nCard: ****"
            << cardNumber.substr(cardNumber.size() > 4 ? cardNumber.size() - 4 : 0)
            << "\nOperation: " << type << "\nAmount: " << amount << " RUB\nResult: " << result
            << "\nBalance: " << balanceAfter << " RUB\n" << message << '\n';
        return out.str();
    }
};
