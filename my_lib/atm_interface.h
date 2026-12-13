#pragma once

#include "atm.h"
#include <filesystem>

/// @brief manages atm screens and sends user actions to the bank model
class ATMInterface {
public:
    enum class Screen { Role, Card, Pin, Menu, Balance, Deposit, Withdraw,
        ConfirmDeposit, ConfirmWithdraw, Message, Blocked, History, Receipt,
        Cassettes, AdminLogin, AdminMenu, CreateClient, CreateAccount,
        IssueCardAccount, IssueCardPin, Replenish, ConfirmReplenish,
        Clients, Accounts, Cards };
private:
    ATM& atm;
    Screen screen = Screen::Role;
    bool adminMode = false;
    std::string input, message, details, accountNumber;
    std::array<int, 3> notes{};
    int amount = 0;
    std::array<int, 3> issuedNotes{};
    std::vector<std::string> rows;
    std::size_t page = 0;
    unsigned long long selectedOperation = 0;
    std::filesystem::path receiptDirectory;
    void resetInput(Screen next);
    void showRows(Screen next, std::vector<std::string> values);
public:
    explicit ATMInterface(ATM& atm, const std::filesystem::path& receiptDirectory = "receipts")
        : atm(atm), receiptDirectory(receiptDirectory) {}
    Screen getScreen() const { return screen; }
    const std::string& getInput() const { return input; }
    const std::string& getMessage() const { return message; }
    const std::string& getDetails() const { return details; }
    const std::array<int, 3>& getNotes() const { return notes; }
    long long getDepositTotal() const;
    int getAmount() const { return amount; }
    int getBalance() const { return atm.getBalance(); }
    int getRemainingAttempts() const { return atm.getRemainingAttempts(); }
    const std::vector<std::string>& getRows() const { return rows; }
    std::size_t getPage() const { return page; }
    bool isAdminMode() const { return adminMode; }
    bool hasIssuedCash() const { return issuedNotes != std::array<int, 3>{}; }
    const std::array<int, 3>& getIssuedNotes() const { return issuedNotes; }
    /// @brief marks the cash as collected without taking money again
    void collectCash();
    bool isEntryScreen() const;
    bool isSecretInput() const;
    void chooseClient();
    void chooseAdmin();
    void digit(char value);
    void textInput(const std::string& value);
    void backspace();
    void clear();
    /// @brief checks the current input and moves to the next step
    void submit();
    void openBalance();
    void openDeposit();
    void openWithdraw();
    /// @brief shows the active account history in a list
    void openHistory();
    void openCassettes();
    void openClients();
    void openAccounts();
    void openCards();
    void openCreateClient();
    void openCreateAccount();
    void openIssueCard();
    void openReplenish();
    void changePage(int delta);
    void openReceipt(std::size_t index);
    /// @brief saves the open receipt as a text file and shows the result
    void saveReceipt();
    /// @brief adds or removes one note from the selected value
    void changeNotes(int index, int delta);
    /// @brief completes or cancels the current cash action and shows the result
    void confirmOperation(bool confirmed);
    void back();
    /// @brief closes both roles and returns to the role selection screen
    void returnCard();
};
