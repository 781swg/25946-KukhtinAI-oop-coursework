#include "bank.h"

#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
std::string makeNumber(std::size_t index) {
    std::ostringstream out;
    out << std::setw(4) << std::setfill('0') << index;
    return out.str();
}
unsigned long long readUnsigned(std::istream& in) {
    std::string token;
    if (!(in >> token) || token.empty() || token.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("Invalid operation number");
    return std::stoull(token);
}
std::size_t section(std::istream& in, const std::string& expected) {
    std::string tag;
    long long count;
    if (!(in >> tag >> count) || tag != expected || count < 0 || count > 100000) {
        throw std::runtime_error("Invalid state section: " + expected);
    }
    return static_cast<std::size_t>(count);
}
}

Bank::Bank(bool demo) {
    if (demo) {
        clients.emplace_back("0001", "Demo client");
        accounts.emplace_back("0001", "0001", 1000);
        cards.emplace_back("0001", "0001", "1234");
    }
}

std::string Bank::createClient(const std::string& name) {
    if (clients.size() >= 100000) throw std::overflow_error("Client limit exceeded");
    std::string number = makeNumber(clients.size() + 1);
    clients.emplace_back(number, name);
    return number;
}

std::string Bank::createAccount(const std::string& clientNumber) {
    bool found = false;
    for (const auto& client : clients) if (client.getNumber() == clientNumber) found = true;
    if (!found) throw std::invalid_argument("Unknown client");
    if (accounts.size() >= 100000) throw std::overflow_error("Account limit exceeded");
    std::string number = makeNumber(accounts.size() + 1);
    accounts.emplace_back(number, clientNumber);
    return number;
}

std::string Bank::issueCard(const std::string& accountNumber, const std::string& pin) {
    getAccount(accountNumber);
    if (cards.size() >= 100000) throw std::overflow_error("Card limit exceeded");
    std::string number = makeNumber(cards.size() + 1);
    cards.emplace_back(number, accountNumber, pin);
    return number;
}

Account& Bank::getAccount(const std::string& number) {
    for (auto& account : accounts) if (account.getNumber() == number) return account;
    throw std::invalid_argument("Unknown account");
}
const Account& Bank::getAccount(const std::string& number) const {
    for (const auto& account : accounts) if (account.getNumber() == number) return account;
    throw std::invalid_argument("Unknown account");
}
Card& Bank::getCard(const std::string& number) {
    for (auto& card : cards) if (card.getNumber() == number) return card;
    throw std::invalid_argument("Unknown card");
}
const Card& Bank::getCard(const std::string& number) const {
    for (const auto& card : cards) if (card.getNumber() == number) return card;
    throw std::invalid_argument("Unknown card");
}

void Bank::record(const std::string& cardNumber, const std::string& type, long long amount,
                  const std::string& result, const std::string& message) {
    if (nextOperation == std::numeric_limits<unsigned long long>::max()) {
        throw std::overflow_error("Operation number limit exceeded");
    }
    auto& account = getAccount(getCard(cardNumber).getAccountNumber());
    account.record(Operation(nextOperation, type, amount, result, message, cardNumber, account.getBalance()));
    ++nextOperation;
}

void Bank::write(std::ostream& out) const {
    out << "CLIENTS " << clients.size() << '\n';
    for (const auto& client : clients) out << std::quoted(client.getNumber()) << ' ' << std::quoted(client.getName()) << '\n';
    out << "ACCOUNTS " << accounts.size() << '\n';
    for (const auto& account : accounts) {
        out << std::quoted(account.getNumber()) << ' ' << std::quoted(account.getClientNumber()) << ' '
            << account.getBalance() << ' ' << account.getHistory().size() << '\n';
        for (const auto& op : account.getHistory()) {
            out << op.getNumber() << ' ' << std::quoted(op.getType()) << ' ' << op.getAmount() << ' '
                << std::quoted(op.getResult()) << ' ' << std::quoted(op.getMessage()) << ' '
                << std::quoted(op.getCardNumber()) << ' ' << op.getBalanceAfter() << '\n';
        }
    }
    out << "CARDS " << cards.size() << '\n';
    for (const auto& card : cards) card.write(out);
    out << "NEXT_OPERATION " << nextOperation << "\nEND\n";
}

// Читаем во временный банк: некорректный файл не заменяет рабочие данные.
Bank Bank::read(std::istream& in) {
    Bank bank(false);
    const auto clientCount = section(in, "CLIENTS");
    for (std::size_t i = 0; i < clientCount; ++i) {
        std::string number, name;
        if (!(in >> std::quoted(number) >> std::quoted(name)) || number != makeNumber(i + 1)) {
            throw std::runtime_error("Invalid client record");
        }
        bank.clients.emplace_back(number, name);
    }
    const auto accountCount = section(in, "ACCOUNTS");
    std::set<unsigned long long> operationNumbers;
    unsigned long long maxOperation = 0;
    for (std::size_t i = 0; i < accountCount; ++i) {
        std::string number, owner;
        int balance;
        long long historyCount;
        if (!(in >> std::quoted(number) >> std::quoted(owner) >> balance >> historyCount) ||
            number != makeNumber(i + 1) || historyCount < 0 || historyCount > 100000) {
            throw std::runtime_error("Invalid account record");
        }
        bank.createAccount(owner);
        bank.accounts.back() = Account(number, owner, balance);
        unsigned long long previous = 0;
        for (long long j = 0; j < historyCount; ++j) {
            const unsigned long long id = readUnsigned(in);
            std::string type, result, message, card;
            long long amount;
            int after;
            if (!(in >> std::quoted(type) >> amount >> std::quoted(result) >> std::quoted(message)
                     >> std::quoted(card) >> after) || id <= previous || !operationNumbers.insert(id).second) {
                throw std::runtime_error("Invalid operation history");
            }
            bank.accounts.back().record(Operation(id, type, amount, result, message, card, after));
            previous = id;
            if (id > maxOperation) maxOperation = id;
        }
        long long expectedBalance = balance;
        const auto& history = bank.accounts.back().getHistory();
        for (auto op = history.rbegin(); op != history.rend(); ++op) {
            if (op->getBalanceAfter() != expectedBalance)
                throw std::runtime_error("History balance does not match account");
            if (op->getResult() == "Success") {
                expectedBalance += op->getType() == "Deposit" ? -op->getAmount() : op->getAmount();
                if (expectedBalance < 0 || expectedBalance > std::numeric_limits<int>::max())
                    throw std::runtime_error("Invalid balance transition in history");
            }
        }
    }
    const auto cardCount = section(in, "CARDS");
    for (std::size_t i = 0; i < cardCount; ++i) {
        std::string number, account, pin;
        int attempts;
        if (!(in >> std::quoted(number) >> std::quoted(account) >> std::quoted(pin) >> attempts) ||
            number != makeNumber(i + 1)) throw std::runtime_error("Invalid card record");
        bank.getAccount(account);
        bank.cards.emplace_back(number, account, pin, attempts);
    }
    for (const auto& account : bank.accounts) {
        for (const auto& op : account.getHistory()) {
            if (bank.getCard(op.getCardNumber()).getAccountNumber() != account.getNumber()) {
                throw std::runtime_error("History belongs to another account");
            }
        }
    }
    std::string tag, end, extra;
    if (!(in >> tag) || tag != "NEXT_OPERATION") throw std::runtime_error("Invalid state ending");
    bank.nextOperation = readUnsigned(in);
    if (!(in >> end) || end != "END" ||
        bank.nextOperation <= maxOperation || (in >> extra)) throw std::runtime_error("Invalid state ending");
    return bank;
}
