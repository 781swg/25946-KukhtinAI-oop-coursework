/** @file main.cpp @brief runs the console menus for the client and administrator */

#include "atm.h"

#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

bool readNumber(const std::string& prompt, int& value) {
    std::cout << prompt;
    std::string input, extra;
    if (!std::getline(std::cin, input)) return false;
    std::istringstream stream(input);
    if (!(stream >> value) || (stream >> extra)) {
        throw std::invalid_argument("Enter a whole number");
    }
    return true;
}

bool confirm(long long amount) {
    std::cout << "Confirm " << amount << " RUB (y to confirm, anything else to cancel): ";
    std::string answer;
    return std::getline(std::cin, answer) && answer == "y";
}


bool readNotes(std::array<int, 3>& counts) {
    const int denominations[] = {100, 500, 1000};
    for (int i = 0; i < 3; ++i) {
        if (!readNumber("Number of " + std::to_string(denominations[i]) + " RUB notes: ", counts[i])) return false;
    }
    return true;
}

void showCassettes(const ATM& atm) {
    for (const auto& cassette : atm.getCassettes()) {
        std::cout << cassette.getDenomination() << " RUB x " << cassette.getCount() << '\n';
    }
    std::cout << "Total cash: " << atm.getCash() << " RUB\n";
}

/// @brief runs the administrator menu until the user signs out
void adminMenu(ATM& atm) {
    std::string choice;
    while (true) {
        std::cout << "\nADMIN\n1. Create client\n2. Open account\n3. Issue card\n"
                     "4. List clients and accounts\n5. Replenish cassettes\n0. Logout\n> ";
        if (!std::getline(std::cin, choice) || choice == "0") break;
        try {
            if (choice == "1") {
                std::cout << "Client name: ";
                std::string name;
                if (!std::getline(std::cin, name)) break;
                const auto number = atm.createClient(name);
                std::cout << "Client created: " << number << '\n';
            } else if (choice == "2") {
                std::cout << "Client number: ";
                std::string owner;
                if (!std::getline(std::cin, owner)) break;
                const auto number = atm.createAccount(owner);
                std::cout << "Account created: " << number << " (0 RUB)\n";
            } else if (choice == "3") {
                std::cout << "Account number: ";
                std::string account, pin;
                if (!std::getline(std::cin, account)) break;
                std::cout << "New card PIN (four digits): ";
                if (!std::getline(std::cin, pin)) break;
                const auto number = atm.issueCard(account, pin);
                std::cout << "Card issued: " << number << '\n';
            } else if (choice == "4") {
                for (const auto& client : atm.getClients()) {
                    std::cout << "Client " << client.getNumber() << ": " << client.getName() << '\n';
                    for (const auto& account : atm.getAccounts()) {
                        if (account.getClientNumber() == client.getNumber()) {
                            std::cout << "  Account " << account.getNumber() << ": " << account.getBalance() << " RUB\n";
                            for (const auto& card : atm.getCards()) {
                                if (card.getAccountNumber() == account.getNumber()) {
                                    std::cout << "    Card " << card.getNumber()
                                              << (card.isBlocked() ? " [blocked]" : "") << '\n';
                                }
                            }
                        }
                    }
                }
                showCassettes(atm);
            } else if (choice == "5") {
                std::array<int, 3> notes{};
                if (!readNotes(notes)) break;
                if (confirm(100LL * notes[0] + 500LL * notes[1] + 1000LL * notes[2])) {
                    atm.replenish(notes);
                    std::cout << "Cassettes replenished. Account balances unchanged.\n";
                } else std::cout << "Replenishment cancelled\n";
            } else std::cout << "Unknown command\n";
        } catch (const std::exception& error) {
            std::cout << "Admin action rejected: " << error.what() << '\n';
        }
    }
    atm.logoutAdmin();
}

/// @brief checks the pin and runs the client menu until the card is returned
void clientMenu(ATM& atm, const std::filesystem::path& receiptDirectory) {
    std::string pin;
    while (!atm.isBlocked()) {
        std::cout << "Enter PIN (c to return card): ";
        if (!std::getline(std::cin, pin) || pin == "c") return;
        if (atm.login(pin)) break;
        std::cout << "Wrong PIN. Attempts left: " << atm.getRemainingAttempts() << '\n';
    }
    if (atm.isBlocked()) {
        std::cout << "Card blocked. Other cards can still be used.\n";
        return;
    }
    std::string choice;
    while (true) {
        std::cout << "\n1. Show balance\n2. Deposit notes\n3. Withdraw\n"
                     "4. Operation history\n5. Cash cassettes\n6. Receipt\n0. Return card\n> ";
        if (!std::getline(std::cin, choice) || choice == "0") break;
        try {
            if (choice == "1") {
                std::cout << "Balance: " << atm.getBalance() << " RUB\n";
            } else if (choice == "2") {
                std::array<int, 3> notes{};
                if (!readNotes(notes)) break;
                bool accepted = confirm(100LL * notes[0] + 500LL * notes[1] + 1000LL * notes[2]);
                atm.deposit(notes, accepted);
                std::cout << (accepted ? "Deposit completed" : "Cancelled. Notes returned") << '\n';
                std::cout << atm.getHistory().back().receipt();
            } else if (choice == "3") {
                int amount;
                if (!readNumber("Amount in RUB: ", amount)) break;
                bool accepted = confirm(amount);
                const auto notes = atm.withdraw(amount, accepted);
                if (accepted) {
                    std::cout << "Issued: 100 RUB x " << notes[0] << ", 500 RUB x "
                              << notes[1] << ", 1000 RUB x " << notes[2] << '\n';
                } else std::cout << "Operation cancelled\n";
                std::cout << atm.getHistory().back().receipt();
            } else if (choice == "4") {
                if (atm.getHistory().empty()) std::cout << "No operations yet\n";
                for (const auto& op : atm.getHistory()) {
                    std::cout << '#' << op.getNumber() << " | " << op.getType() << " | " << op.getAmount()
                              << " RUB | " << op.getResult() << " | " << op.getMessage() << '\n';
                }
            } else if (choice == "5") {
                showCassettes(atm);
            } else if (choice == "6") {
                int number;
                if (!readNumber("Operation number from history: ", number)) break;
                if (number <= 0) throw std::invalid_argument("Invalid operation number");
                std::cout << atm.getReceipt(static_cast<unsigned long long>(number));
                std::cout << "Save receipt to a text file? (y): ";
                std::string answer;
                if (!std::getline(std::cin, answer)) break;
                if (answer == "y") {
                    std::filesystem::create_directories(receiptDirectory);
                    const auto path = receiptDirectory / ("receipt_" + std::to_string(number) + ".txt");
                    atm.saveReceipt(static_cast<unsigned long long>(number), path.string());
                    std::cout << "Receipt saved: " << path << '\n';
                }
            } else std::cout << "Unknown command\n";
        } catch (const std::exception& error) {
            std::cout << "Operation rejected: " << error.what() << '\n';
        }
    }
}

/// @brief starts the console atm and lets the user choose a role
int main(int argc, char** argv) {
    try {
        const auto statePath = argc > 1 ? std::filesystem::absolute(argv[1]) :
            std::filesystem::absolute(argv[0]).parent_path() / "data" / "atm_state.sqlite3";
        ATM atm({20, 10, 3}, statePath.string());
        std::cout << "ATM simulator\nFirst-run demo card: 0001, PIN: 1234\nState: " << statePath << '\n';
        std::string choice;
        while (true) {
            std::cout << "\n1. Insert card\n2. Administrator\n0. Exit simulator\n> ";
            if (!std::getline(std::cin, choice) || choice == "0") break;
            try {
                if (choice == "1") {
                    std::cout << "Card number: ";
                    std::string number;
                    if (!std::getline(std::cin, number)) break;
                    atm.insertCard(number);
                    try {
                        clientMenu(atm, statePath.parent_path() / "receipts");
                    } catch (...) {
                        atm.ejectCard();
                        throw;
                    }
                    atm.ejectCard();
                    std::cout << "Card returned. Session ended.\n";
                } else if (choice == "2") {
                    std::cout << "Administrator password: ";
                    std::string password;
                    if (!std::getline(std::cin, password)) break;
                    if (atm.loginAdmin(password)) adminMenu(atm);
                    else std::cout << "Wrong administrator password\n";
                } else std::cout << "Unknown command\n";
            } catch (const std::exception& error) {
                std::cout << "Action rejected: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Cannot open simulator: " << error.what() << '\n';
        return 1;
    }
}
