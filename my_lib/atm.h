#pragma once

#include "bank.h"
#include "cash_cassette.h"
#include "transaction.h"
#include <array>

/// @brief runs the atm sessions and saves the bank and cash state
class ATM {
private:
    Bank bank;
    std::array<CashCassette, 3> cassettes;
    std::string currentCard;
    bool authenticated = false;
    bool administrator = false;
    std::string stateFile;
    long long databaseVersion = 0;

    /// @brief checks that a client has signed in with an unblocked card
    void requireLogin() const;
    void requireAdmin() const;
    int cashTotal() const;
    Account& activeAccount();
    const Account& activeAccount() const;
    /// @brief runs a bank operation on a copy and saves its result
    std::array<int, 3> execute(const Transaction& transaction, bool confirmed);
    /// @brief saves the new state before replacing the current state
    void commit(ATM updated);

public:
    /// @brief starts the atm with demo data or loads a saved state
    explicit ATM(const std::array<int, 3>& counts = {20, 10, 3}, const std::string& stateFile = "");
    /// @brief inserts a card using its registered number
    void insertCard(const Card& card);
    /// @brief checks the card number and starts a client session
    void insertCard(const std::string& number);
    /// @brief returns the card and ends the client session
    void ejectCard();
    bool hasCard() const;
    /// @brief checks the pin and saves failed tries until the card is blocked
    bool login(const std::string& pin);
    void logout();
    int getBalance() const;
    int getCash() const;
    int getRemainingAttempts() const;
    bool isBlocked() const;
    const std::array<CashCassette, 3>& getCassettes() const;
    const std::vector<Operation>& getHistory() const;
    /// @brief accepts the selected notes when confirmed or logs a valid cancelled deposit
    void deposit(const std::array<int, 3>& counts, bool confirmed = true);
    /// @brief gives the exact ammount in notes when the request is valid and confirmed
    /// @param amount amount to take out in rubles
    /// @param confirmed true to perform the action or false to cancel it
    /// @return the note counts for the amount or zero counts after cancellation
    std::array<int, 3> withdraw(int amount, bool confirmed = true);
    /// @brief makes a reciept for an operation from the active account
    std::string getReceipt(unsigned long long operationNumber) const;
    /// @brief writes a receipt and keeps the state files safe
    void saveReceipt(unsigned long long operationNumber, const std::string& path) const;
    /// @brief checks the admin password when no card is inserted
    bool loginAdmin(const std::string& password);
    void logoutAdmin();
    const std::vector<Client>& getClients() const;
    const std::vector<Account>& getAccounts() const;
    const std::vector<Card>& getCards() const;
    /// @brief creates and saves a client and returns its number
    std::string createClient(const std::string& name);
    /// @brief opens and saves a new account with a zero balance
    std::string createAccount(const std::string& clientNumber);
    /// @brief adds and saves a card with a four digit pin
    std::string issueCard(const std::string& accountNumber, const std::string& pin);
    /// @brief adds notes to the cassettes without changing account balances
    void replenish(const std::array<int, 3>& counts);
};
