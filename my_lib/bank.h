#pragma once

#include "account.h"
#include "card.h"
#include "client.h"
#include <istream>
#include <vector>

/// @brief holds the bank records and checks their links when loading
class Bank {
    friend class SQLiteStore;
private:
    std::vector<Client> clients;
    std::vector<Account> accounts;
    std::vector<Card> cards;
    unsigned long long nextOperation = 1;

public:
    explicit Bank(bool demo = true);
    std::string createClient(const std::string& name);
    std::string createAccount(const std::string& clientNumber);
    std::string issueCard(const std::string& accountNumber, const std::string& pin);
    Account& getAccount(const std::string& number);
    const Account& getAccount(const std::string& number) const;
    Card& getCard(const std::string& number);
    const Card& getCard(const std::string& number) const;
    const std::vector<Client>& getClients() const { return clients; }
    const std::vector<Account>& getAccounts() const { return accounts; }
    const std::vector<Card>& getCards() const { return cards; }
    /// @brief adds a result to the account history and moves to the next operation number
    void record(const std::string& cardNumber, const std::string& type, long long amount,
                const std::string& result, const std::string& message);
    /// @brief loads and checks bank records from the old text format
    static Bank read(std::istream& in);
};
