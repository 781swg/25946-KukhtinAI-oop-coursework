#include "atm_interface.h"

#include <limits>
#include <stdexcept>

long long ATMInterface::getDepositTotal() const {
    return 100LL * notes[0] + 500LL * notes[1] + 1000LL * notes[2];
}

bool ATMInterface::isEntryScreen() const {
    return screen == Screen::Card || screen == Screen::Pin || screen == Screen::Withdraw ||
        screen == Screen::AdminLogin || screen == Screen::CreateClient ||
        screen == Screen::CreateAccount || screen == Screen::IssueCardAccount || screen == Screen::IssueCardPin;
}
bool ATMInterface::isSecretInput() const {
    return screen == Screen::Pin || screen == Screen::AdminLogin || screen == Screen::IssueCardPin;
}
void ATMInterface::resetInput(Screen next) {
    input.clear();
    message.clear();
    details.clear();
    screen = next;
}
void ATMInterface::chooseClient() {
    if (screen == Screen::Role) { adminMode = false; resetInput(Screen::Card); }
}
void ATMInterface::chooseAdmin() {
    if (screen == Screen::Role) resetInput(Screen::AdminLogin);
}
void ATMInterface::textInput(const std::string& value) {
    for (std::size_t offset = 0; offset < value.size();) {
        const unsigned char lead = static_cast<unsigned char>(value[offset]);
        if (screen != Screen::CreateClient || lead < 128) {
            digit(value[offset++]);
            continue;
        }
        const std::size_t length = lead >= 0xC2 && lead <= 0xDF ? 2 :
            (lead >= 0xE0 && lead <= 0xEF ? 3 : (lead >= 0xF0 && lead <= 0xF4 ? 4 : 0));
        if (length == 0 || offset + length > value.size()) return;
        for (std::size_t i = 1; i < length; ++i)
            if ((static_cast<unsigned char>(value[offset + i]) & 0xC0) != 0x80) return;
        if (input.size() + length > 120) return;
        input.append(value, offset, length);
        message.clear();
        offset += length;
    }
}
void ATMInterface::digit(char value) {
    if (!isEntryScreen()) return;
    const bool text = screen == Screen::CreateClient || screen == Screen::AdminLogin;
    const std::size_t limit = screen == Screen::CreateClient ? 120 :
        (screen == Screen::AdminLogin ? 32 : (screen == Screen::Pin || screen == Screen::IssueCardPin ? 4 :
        (screen == Screen::Withdraw ? 10 : 16)));
    if (input.size() < limit && ((value >= '0' && value <= '9') ||
        (text && static_cast<unsigned char>(value) >= 32 && value != 127))) {
        input += value;
        message.clear();
    }
}
void ATMInterface::backspace() {
    if (!isEntryScreen() || input.empty()) return;
    // Удаляем целый символ UTF-8, а не последний байт русского имени.
    std::size_t pos = input.size() - 1;
    while (pos > 0 && (static_cast<unsigned char>(input[pos]) & 0xC0) == 0x80) --pos;
    input.erase(pos);
    message.clear();
}
void ATMInterface::clear() {
    if (isEntryScreen()) { input.clear(); message.clear(); }
}

void ATMInterface::submit() {
    try {
        if (screen == Screen::Card) {
            if (input.empty()) throw std::invalid_argument("Enter a card number");
            atm.insertCard(input);
            resetInput(atm.isBlocked() ? Screen::Blocked : Screen::Pin);
        } else if (screen == Screen::Pin) {
            if (input.size() != 4) throw std::invalid_argument("Enter four digits");
            const bool accepted = atm.login(input);
            input.clear();
            if (accepted) resetInput(Screen::Menu);
            else if (atm.isBlocked()) resetInput(Screen::Blocked);
            else message = "Wrong PIN";
        } else if (screen == Screen::AdminLogin) {
            const bool accepted = atm.loginAdmin(input);
            input.clear();
            if (!accepted) throw std::invalid_argument("Wrong administrator password");
            adminMode = true;
            resetInput(Screen::AdminMenu);
        } else if (screen == Screen::CreateClient) {
            const auto number = atm.createClient(input);
            resetInput(Screen::Message);
            message = "Client created " + number;
        } else if (screen == Screen::CreateAccount) {
            const auto number = atm.createAccount(input);
            resetInput(Screen::Message);
            message = "Account created " + number + ". Balance 0 RUB";
        } else if (screen == Screen::IssueCardAccount) {
            bool found = false;
            for (const auto& account : atm.getAccounts()) if (account.getNumber() == input) found = true;
            if (!found) throw std::invalid_argument("Unknown account");
            accountNumber = input;
            resetInput(Screen::IssueCardPin);
        } else if (screen == Screen::IssueCardPin) {
            const auto number = atm.issueCard(accountNumber, input);
            accountNumber.clear();
            resetInput(Screen::Message);
            message = "Card issued " + number;
        } else if (screen == Screen::Withdraw) {
            if (input.empty()) throw std::invalid_argument("Enter an amount");
            const long long value = std::stoll(input);
            if (value <= 0 || value > std::numeric_limits<int>::max())
                throw std::invalid_argument("Enter a positive amount within INT limit");
            amount = static_cast<int>(value);
            message.clear();
            screen = Screen::ConfirmWithdraw;
        } else if (screen == Screen::Deposit || screen == Screen::Replenish) {
            if (getDepositTotal() <= 0) throw std::invalid_argument("Select at least one note");
            message.clear();
            screen = screen == Screen::Deposit ? Screen::ConfirmDeposit : Screen::ConfirmReplenish;
        } else if (screen == Screen::ConfirmDeposit || screen == Screen::ConfirmWithdraw || screen == Screen::ConfirmReplenish) {
            confirmOperation(true);
        }
    } catch (const std::exception& error) { message = error.what(); }
}

void ATMInterface::openBalance() {
    if (screen == Screen::Menu) resetInput(Screen::Balance);
}
void ATMInterface::openDeposit() {
    if (screen != Screen::Menu) return;
    notes = {};
    resetInput(Screen::Deposit);
}
void ATMInterface::openWithdraw() {
    if (screen == Screen::Menu) resetInput(Screen::Withdraw);
}
void ATMInterface::openReplenish() {
    if (screen != Screen::AdminMenu) return;
    notes = {};
    resetInput(Screen::Replenish);
}
void ATMInterface::openCreateClient() {
    if (screen == Screen::AdminMenu) resetInput(Screen::CreateClient);
}
void ATMInterface::openCreateAccount() {
    if (screen == Screen::AdminMenu) resetInput(Screen::CreateAccount);
}
void ATMInterface::openIssueCard() {
    if (screen == Screen::AdminMenu) resetInput(Screen::IssueCardAccount);
}
void ATMInterface::showRows(Screen next, std::vector<std::string> values) {
    resetInput(next);
    rows = std::move(values);
    page = 0;
}
void ATMInterface::openHistory() {
    if (screen != Screen::Menu) return;
    std::vector<std::string> values;
    for (const auto& op : atm.getHistory())
        values.push_back("#" + std::to_string(op.getNumber()) + " " + op.getType() + " " +
            std::to_string(op.getAmount()) + " RUB " + op.getResult());
    showRows(Screen::History, std::move(values));
}
void ATMInterface::openCassettes() {
    if (screen != Screen::Menu && screen != Screen::AdminMenu) return;
    std::vector<std::string> values;
    for (const auto& cassette : atm.getCassettes())
        values.push_back(std::to_string(cassette.getDenomination()) + " RUB X " + std::to_string(cassette.getCount()));
    values.push_back("TOTAL " + std::to_string(atm.getCash()) + " RUB");
    showRows(Screen::Cassettes, std::move(values));
}
void ATMInterface::openClients() {
    if (screen != Screen::AdminMenu) return;
    std::vector<std::string> values;
    for (const auto& client : atm.getClients()) values.push_back(client.getNumber() + " " + client.getName());
    showRows(Screen::Clients, std::move(values));
}
void ATMInterface::openAccounts() {
    if (screen != Screen::AdminMenu) return;
    std::vector<std::string> values;
    for (const auto& account : atm.getAccounts())
        values.push_back(account.getNumber() + " OWNER " + account.getClientNumber() + " " + std::to_string(account.getBalance()) + " RUB");
    showRows(Screen::Accounts, std::move(values));
}
void ATMInterface::openCards() {
    if (screen != Screen::AdminMenu) return;
    std::vector<std::string> values;
    for (const auto& card : atm.getCards())
        values.push_back(card.getNumber() + " ACCOUNT " + card.getAccountNumber() + (card.isBlocked() ? " BLOCKED" : " ACTIVE"));
    showRows(Screen::Cards, std::move(values));
}
void ATMInterface::changePage(int delta) {
    if (screen != Screen::History && screen != Screen::Clients && screen != Screen::Accounts &&
        screen != Screen::Cards && screen != Screen::Cassettes) return;
    if (delta == 1 && (page + 1) * 4 < rows.size()) ++page;
    else if (delta == -1 && page > 0) --page;
}
void ATMInterface::openReceipt(std::size_t index) {
    if (screen != Screen::History || index >= atm.getHistory().size()) return;
    selectedOperation = atm.getHistory()[index].getNumber();
    showRows(Screen::Receipt, {});
    std::istringstream receipt(atm.getReceipt(selectedOperation));
    std::string line;
    while (std::getline(receipt, line)) rows.push_back(line);
}
void ATMInterface::saveReceipt() {
    if (screen != Screen::Receipt) return;
    try {
        std::filesystem::create_directories(receiptDirectory);
        const auto path = receiptDirectory / ("receipt_" + std::to_string(selectedOperation) + ".txt");
        atm.saveReceipt(selectedOperation, path.string());
        message = "Saved " + path.filename().string();
    } catch (const std::exception& error) { message = error.what(); }
}
void ATMInterface::changeNotes(int index, int delta) {
    if ((screen != Screen::Deposit && screen != Screen::Replenish) || index < 0 || index >= 3 ||
        (delta != 1 && delta != -1)) return;
    if (notes[index] + delta >= 0 && notes[index] + delta <= 9999) notes[index] += delta;
    message.clear();
}
void ATMInterface::confirmOperation(bool confirmed) {
    if (screen != Screen::ConfirmDeposit && screen != Screen::ConfirmWithdraw && screen != Screen::ConfirmReplenish) return;
    details.clear();
    try {
        if (screen == Screen::ConfirmDeposit) {
            atm.deposit(notes, confirmed);
            message = confirmed ? "Deposit completed" : "Cancelled. Notes returned";
        } else if (screen == Screen::ConfirmReplenish) {
            if (confirmed) atm.replenish(notes);
            message = confirmed ? "Cassettes replenished" : "Replenishment cancelled";
        } else {
            const auto issued = atm.withdraw(amount, confirmed);
            message = confirmed ? "Withdrawal completed" : "Operation cancelled";
            if (confirmed) {
                issuedNotes = issued;
                details = "100 X " + std::to_string(issued[0]) + "   500 X " +
                    std::to_string(issued[1]) + "   1000 X " + std::to_string(issued[2]);
            }
        }
    } catch (const std::exception& error) { message = error.what(); }
    input.clear();
    notes = {};
    amount = 0;
    screen = Screen::Message;
}
void ATMInterface::collectCash() {
    if (screen != Screen::Message || !hasIssuedCash()) return;
    issuedNotes = {};
    details = "Cash collected";
}
void ATMInterface::returnCard() {
    atm.ejectCard();
    atm.logoutAdmin();
    adminMode = false;
    resetInput(Screen::Role);
    notes = {};
    amount = 0;
    issuedNotes = {};
    selectedOperation = 0;
    accountNumber.clear();
    rows.clear();
    page = 0;
}
void ATMInterface::back() {
    if (screen == Screen::ConfirmDeposit || screen == Screen::ConfirmWithdraw || screen == Screen::ConfirmReplenish) {
        confirmOperation(false);
    } else if (screen == Screen::Pin || screen == Screen::Blocked || screen == Screen::Menu ||
               screen == Screen::Card || screen == Screen::AdminLogin || screen == Screen::AdminMenu) {
        returnCard();
    } else if (screen == Screen::Receipt) {
        resetInput(Screen::Menu);
        openHistory();
    } else if (screen == Screen::IssueCardPin) {
        accountNumber.clear();
        resetInput(Screen::IssueCardAccount);
    } else if (screen != Screen::Role) {
        issuedNotes = {};
        notes = {};
        amount = 0;
        resetInput(adminMode ? Screen::AdminMenu : Screen::Menu);
    }
}
