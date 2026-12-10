#pragma once

#include "account.h"
#include "card.h"
#include "client.h"
#include <istream>
#include <ostream>
#include <vector>

/** @brief Банк: владеет реестрами и проверяет связи при загрузке. */
class Bank {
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
    void record(const std::string& cardNumber, const std::string& type, long long amount,
                const std::string& result, const std::string& message);
    void write(std::ostream& out) const;
    static Bank read(std::istream& in);
};
