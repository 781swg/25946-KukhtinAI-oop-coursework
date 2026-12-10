#include "atm.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

ATM::ATM(const std::array<int, 3>& counts, const std::string& stateFile)
    : cassettes{CashCassette(100, counts[0]), CashCassette(500, counts[1]), CashCassette(1000, counts[2])},
      stateFile(stateFile) {
    long long total = 100LL * counts[0] + 500LL * counts[1] + 1000LL * counts[2];
    if (total > std::numeric_limits<int>::max()) throw std::overflow_error("ATM cash limit exceeded");
    if (stateFile.empty()) return;
    std::filesystem::path source(stateFile);
    bool recovering = false;
    if (!std::filesystem::exists(source) && std::filesystem::exists(stateFile + ".bak")) {
        source = stateFile + ".bak";
        recovering = true;
    }
    if (std::filesystem::exists(source)) {
        if (!std::filesystem::is_regular_file(source) || std::filesystem::file_size(source) > 10000000) {
            throw std::runtime_error("Invalid or oversized state file");
        }
        std::ifstream in(source);
        std::string header;
        int version, a, b, c;
        if (!(in >> header >> version >> a >> b >> c) || header != "ATM_STATE" || version != 1) {
            throw std::runtime_error("Cannot read state header; original file was preserved");
        }
        const std::array<CashCassette, 3> loaded = {CashCassette(100, a), CashCassette(500, b), CashCassette(1000, c)};
        if (100LL * a + 500LL * b + 1000LL * c > std::numeric_limits<int>::max()) {
            throw std::runtime_error("Invalid cash total in state file");
        }
        bank = Bank::read(in);
        cassettes = loaded;
        if (recovering) saveState();
    } else {
        saveState();
    }
}

// Снимок содержит банк и купюры вместе. Резервная копия позволяет восстановить
// прежнее состояние, если замена файла была прервана между переименованиями.
void ATM::saveState() const {
    if (stateFile.empty()) return;
    namespace fs = std::filesystem;
    fs::path path(stateFile), temporary(stateFile + ".tmp"), backup(stateFile + ".bak");
    if (!path.parent_path().empty()) fs::create_directories(path.parent_path());
    std::ofstream out(temporary, std::ios::trunc);
    out << "ATM_STATE 1\n" << cassettes[0].getCount() << ' ' << cassettes[1].getCount()
        << ' ' << cassettes[2].getCount() << '\n';
    bank.write(out);
    if (out.tellp() > 10000000) throw std::runtime_error("State file size limit exceeded");
    out.flush();
    if (!out) throw std::runtime_error("Cannot write state file; operation not committed");
    out.close();
    if (!out) throw std::runtime_error("Cannot close state file; operation not committed");
    bool hadOriginal = fs::exists(path);
    if (hadOriginal) {
        if (fs::exists(backup)) {
            if (!fs::is_regular_file(backup)) throw std::runtime_error("Invalid backup path");
            fs::remove(backup);
        }
        fs::rename(path, backup);
    }
    try {
        fs::rename(temporary, path);
    } catch (...) {
        if (hadOriginal) fs::rename(backup, path);
        throw;
    }
    std::error_code ignored;
    fs::remove(backup, ignored);
}

// Сначала сохраняем изменённую копию, только затем меняем рабочую модель.
void ATM::commit(ATM updated) {
    updated.saveState();
    *this = std::move(updated);
}

void ATM::insertCard(const Card& card) { insertCard(card.getNumber()); }
void ATM::insertCard(const std::string& number) {
    if (hasCard() || administrator) throw std::logic_error("End the current session first");
    bank.getCard(number);
    currentCard = number;
    authenticated = false;
}
void ATM::ejectCard() { authenticated = false; currentCard.clear(); }
bool ATM::hasCard() const { return !currentCard.empty(); }
void ATM::logout() { ejectCard(); }

bool ATM::login(const std::string& pin) {
    authenticated = false;
    if (!hasCard()) throw std::logic_error("Insert a card first");
    ATM updated = *this;
    bool accepted = updated.bank.getCard(currentCard).login(pin);
    updated.authenticated = accepted;
    commit(std::move(updated));
    return accepted;
}
int ATM::getRemainingAttempts() const {
    if (!hasCard()) throw std::logic_error("Insert a card first");
    return bank.getCard(currentCard).getRemainingAttempts();
}
bool ATM::isBlocked() const {
    return hasCard() && bank.getCard(currentCard).isBlocked();
}
void ATM::requireLogin() const {
    if (!hasCard() || !authenticated || isBlocked()) throw std::logic_error("Insert a card and enter PIN first");
}
void ATM::requireAdmin() const {
    if (!administrator) throw std::logic_error("Administrator login required");
}
Account& ATM::activeAccount() { return bank.getAccount(bank.getCard(currentCard).getAccountNumber()); }
const Account& ATM::activeAccount() const { return bank.getAccount(bank.getCard(currentCard).getAccountNumber()); }
int ATM::getBalance() const { requireLogin(); return activeAccount().getBalance(); }
int ATM::cashTotal() const {
    int total = 0;
    for (const auto& cassette : cassettes) total += cassette.getDenomination() * cassette.getCount();
    return total;
}
int ATM::getCash() const { if (!administrator) requireLogin(); return cashTotal(); }
const std::array<CashCassette, 3>& ATM::getCassettes() const {
    if (!administrator) requireLogin();
    return cassettes;
}
const std::vector<Operation>& ATM::getHistory() const { requireLogin(); return activeAccount().getHistory(); }

// Полиморфный вызов: ATM не выбирает алгоритм внесения/снятия вручную.
std::array<int, 3> ATM::execute(const Transaction& transaction, bool confirmed) {
    requireLogin();
    ATM updated = *this;
    std::array<int, 3> notes{};
    try {
        notes = transaction.apply(updated.activeAccount(), updated.cassettes, confirmed);
    } catch (const std::exception& error) {
        updated.bank.record(currentCard, transaction.getType(), transaction.getAmount(), "Rejected", error.what());
        commit(std::move(updated));
        throw;
    }
    updated.bank.record(currentCard, transaction.getType(), transaction.getAmount(),
                        confirmed ? "Success" : "Cancelled",
                        confirmed ? "Operation completed" : "Operation cancelled; money unchanged");
    commit(std::move(updated));
    return notes;
}

void ATM::deposit(const std::array<int, 3>& counts, bool confirmed) {
    const DepositTransaction transaction(counts);
    execute(transaction, confirmed);
}

std::array<int, 3> ATM::withdraw(int amount, bool confirmed) {
    const WithdrawTransaction transaction(amount);
    return execute(transaction, confirmed);
}

std::string ATM::getReceipt(unsigned long long operationNumber) const {
    for (const auto& operation : getHistory()) {
        if (operation.getNumber() == operationNumber) return operation.receipt();
    }
    throw std::invalid_argument("Operation not found in this account");
}
void ATM::saveReceipt(unsigned long long operationNumber, const std::string& path) const {
    const auto receipt = getReceipt(operationNumber);
    if (!stateFile.empty()) {
        namespace fs = std::filesystem;
        const auto target = fs::weakly_canonical(path);
        for (const auto& suffix : {"", ".tmp", ".bak"}) {
            const fs::path state = stateFile + std::string(suffix);
            if (target == fs::weakly_canonical(state) ||
                (fs::exists(path) && fs::exists(state) && fs::equivalent(path, state)))
                throw std::invalid_argument("Receipt path conflicts with state file");
        }
    }
    std::ofstream out(path);
    out << receipt;
    out.close();
    if (!out) throw std::runtime_error("Cannot save receipt");
}

bool ATM::loginAdmin(const std::string& password) {
    administrator = false;
    if (hasCard()) throw std::logic_error("Return the card before administrator login");
    administrator = password == "admin123";
    return administrator;
}
void ATM::logoutAdmin() { administrator = false; }
const std::vector<Client>& ATM::getClients() const { requireAdmin(); return bank.getClients(); }
const std::vector<Account>& ATM::getAccounts() const { requireAdmin(); return bank.getAccounts(); }
const std::vector<Card>& ATM::getCards() const { requireAdmin(); return bank.getCards(); }
std::string ATM::createClient(const std::string& name) {
    requireAdmin();
    ATM updated = *this;
    auto number = updated.bank.createClient(name);
    commit(std::move(updated));
    return number;
}
std::string ATM::createAccount(const std::string& clientNumber) {
    requireAdmin();
    ATM updated = *this;
    auto number = updated.bank.createAccount(clientNumber);
    commit(std::move(updated));
    return number;
}
std::string ATM::issueCard(const std::string& accountNumber, const std::string& pin) {
    requireAdmin();
    ATM updated = *this;
    auto number = updated.bank.issueCard(accountNumber, pin);
    commit(std::move(updated));
    return number;
}
void ATM::replenish(const std::array<int, 3>& counts) {
    requireAdmin();
    long long amount = 100LL * counts[0] + 500LL * counts[1] + 1000LL * counts[2];
    for (int count : counts) if (count < 0) throw std::invalid_argument("Note count must be non-negative");
    if (amount <= 0) throw std::invalid_argument("Add at least one note");
    if (amount > std::numeric_limits<int>::max() - cashTotal()) throw std::overflow_error("ATM cash limit exceeded");
    ATM updated = *this;
    for (int i = 0; i < 3; ++i) {
        updated.cassettes[i] = CashCassette(cassettes[i].getDenomination(), cassettes[i].getCount() + counts[i]);
    }
    commit(std::move(updated));
}
