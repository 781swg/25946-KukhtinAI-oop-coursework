#pragma once

#include <stdexcept>
#include <string>

/** @brief Клиент банка; может владеть несколькими счетами. */
class Client {
private:
    std::string number;
    std::string name;

public:
    Client(const std::string& number, const std::string& name) : number(number), name(name) {
        if (number.empty() || name.empty() || name.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::invalid_argument("Client number and name must not be empty");
        }
    }
    const std::string& getNumber() const { return number; }
    const std::string& getName() const { return name; }
};
