#include "atm_interface.h"
#include <gtest/gtest.h>
#include <chrono>
#include <fstream>
#include <limits>

class Scenario : public ::testing::Test {
protected:
    using Screen = ATMInterface::Screen;
    std::filesystem::path directory;
    void SetUp() override {
        directory = std::filesystem::temp_directory_path() / ("atm-scenario-" + std::to_string(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()));
        std::filesystem::create_directories(directory);
    }
    void TearDown() override { std::filesystem::remove_all(directory); }
    void enter(ATMInterface& ui, const std::string& value) { ui.textInput(value); ui.submit(); }
    void login(ATMInterface& ui, const std::string& card = "0001", const std::string& pin = "1234") {
        ui.chooseClient(); enter(ui, card); enter(ui, pin);
        ASSERT_EQ(ui.getScreen(), Screen::Menu);
    }
    void admin(ATMInterface& ui) {
        ui.chooseAdmin(); enter(ui, "admin123");
        ASSERT_EQ(ui.getScreen(), Screen::AdminMenu);
    }
};

TEST_F(Scenario, AdministratorCreatesTwoAccountsThenClientsUseThemAcrossRestart) {
    const auto file = directory / "state.txt";
    {
        ATM atm({20, 10, 3}, file.string());
        ATMInterface ui(atm);
        ASSERT_EQ(ui.getScreen(), Screen::Role);
        admin(ui);
        ui.openCreateClient(); enter(ui, "Alice Smith");
        EXPECT_EQ(ui.getMessage(), "Client created 0002"); ui.back();
        ui.openCreateAccount(); enter(ui, "0002");
        EXPECT_NE(ui.getMessage().find("0002"), std::string::npos); ui.back();
        ui.openCreateAccount(); enter(ui, "0002"); ui.back();
        ui.openIssueCard(); enter(ui, "0002"); enter(ui, "0123"); ui.back();
        ui.openIssueCard(); enter(ui, "0003"); enter(ui, "5678"); ui.back();
        ui.openReplenish(); ui.changeNotes(0, 1); ui.submit();
        EXPECT_EQ(ui.getScreen(), Screen::ConfirmReplenish);
        EXPECT_EQ(atm.getCash(), 10000);
        ui.submit(); EXPECT_EQ(atm.getCash(), 10100);
        ui.back(); ui.openClients();
        ASSERT_EQ(ui.getRows().size(), 2u);
        EXPECT_EQ(ui.getRows()[1], "0002 Alice Smith");
        ui.back(); ui.openAccounts(); EXPECT_EQ(ui.getRows().size(), 3u);
        ui.back(); ui.openCards(); EXPECT_EQ(ui.getRows().size(), 3u);
        for (const auto& row : ui.getRows()) EXPECT_EQ(row.find("5678"), std::string::npos);
        ui.returnCard();
        login(ui, "0002", "0123");
        ui.openDeposit(); ui.changeNotes(2, 1); ui.submit(); ui.submit();
        EXPECT_EQ(atm.getBalance(), 1000);
        ui.back(); ui.openWithdraw(); enter(ui, "600"); ui.submit();
        EXPECT_EQ(atm.getBalance(), 400);
        ui.back(); ui.openHistory();
        ASSERT_EQ(ui.getRows().size(), 2u);
        ui.openReceipt(0);
        EXPECT_EQ(ui.getScreen(), Screen::Receipt);
        ui.returnCard();
        login(ui, "0003", "5678");
        EXPECT_EQ(atm.getBalance(), 0);
        ui.openHistory(); EXPECT_TRUE(ui.getRows().empty());
    }
    ATM restored({0, 0, 0}, file.string());
    EXPECT_FALSE(restored.hasCard());
    restored.insertCard("0002"); ASSERT_TRUE(restored.login("0123"));
    EXPECT_EQ(restored.getBalance(), 400);
    EXPECT_EQ(restored.getHistory().size(), 2u);
    EXPECT_EQ(restored.getCash(), 10500);
}

TEST_F(Scenario, GraphicalHistoryPaginationAndReceiptExport) {
    ATM atm; ATMInterface ui(atm, directory / "receipts");
    login(ui);
    for (int i = 0; i < 10; ++i) atm.deposit({1, 0, 0});
    ui.openHistory(); ui.changePage(-1); EXPECT_EQ(ui.getPage(), 0u);
    ui.changePage(1); ui.changePage(1); ui.changePage(1);
    EXPECT_EQ(ui.getPage(), 2u);
    ui.changePage(-1); EXPECT_EQ(ui.getPage(), 1u);
    ui.openReceipt(100); EXPECT_EQ(ui.getScreen(), Screen::History);
    ui.openReceipt(4); ASSERT_EQ(ui.getScreen(), Screen::Receipt);
    ui.changePage(1); EXPECT_EQ(ui.getPage(), 0u);
    ui.saveReceipt();
    EXPECT_TRUE(std::filesystem::exists(directory / "receipts" / "receipt_5.txt"));
    std::ifstream in(directory / "receipts" / "receipt_5.txt");
    std::string text((std::istreambuf_iterator<char>(in)), {});
    EXPECT_EQ(text, atm.getReceipt(5));
    ui.back(); EXPECT_EQ(ui.getScreen(), Screen::History);
    ui.back(); ui.openCassettes();
    ASSERT_EQ(ui.getRows().size(), 4u);
    EXPECT_EQ(ui.getRows().back(), "TOTAL 11000 RUB");
}

TEST_F(Scenario, RoleIsolationAndHiddenControlsCannotCreateOrMoveMoney) {
    ATM atm; ATMInterface ui(atm);
    ui.openCreateClient(); ui.openCreateAccount(); ui.openIssueCard(); ui.openReplenish();
    ui.openClients(); ui.openAccounts(); ui.openCards(); ui.openHistory(); ui.openCassettes();
    ui.changePage(1); ui.saveReceipt(); ui.openReceipt(0); ui.confirmOperation(true);
    ui.changeNotes(0, 1); ui.digit('1'); ui.backspace(); ui.clear(); ui.submit(); ui.back();
    EXPECT_EQ(ui.getScreen(), Screen::Role);
    ui.chooseAdmin(); enter(ui, "wrong");
    EXPECT_EQ(ui.getScreen(), Screen::AdminLogin);
    EXPECT_FALSE(ui.getMessage().empty());
    EXPECT_TRUE(ui.getInput().empty());
    ui.back(); login(ui);
    ui.chooseAdmin(); ui.openCreateClient(); ui.openCreateAccount(); ui.openIssueCard(); ui.openReplenish();
    ui.openClients(); ui.openAccounts(); ui.openCards();
    EXPECT_EQ(ui.getScreen(), Screen::Menu);
    EXPECT_THROW(atm.getClients(), std::logic_error);
    EXPECT_EQ(atm.getBalance(), 1000);
    ui.returnCard(); admin(ui);
    ui.openDeposit(); ui.openWithdraw(); ui.openBalance(); ui.openHistory();
    EXPECT_EQ(ui.getScreen(), Screen::AdminMenu);
    EXPECT_THROW(atm.getBalance(), std::logic_error);
    ui.back(); EXPECT_EQ(ui.getScreen(), Screen::Role);
    EXPECT_THROW(atm.getAccounts(), std::logic_error);
}

TEST_F(Scenario, InvalidAdminFormsCanBeCorrectedAndPINNeverAppearsInResult) {
    ATM atm; ATMInterface ui(atm);
    admin(ui);
    ui.openCreateClient(); enter(ui, "   ");
    EXPECT_EQ(ui.getScreen(), Screen::CreateClient);
    ui.clear(); ui.textInput("Алексей"); ui.backspace();
    EXPECT_EQ(ui.getInput(), "Алексе");
    ui.clear(); enter(ui, "Bob"); ui.back();
    ui.openCreateAccount(); enter(ui, "9999");
    EXPECT_EQ(ui.getScreen(), Screen::CreateAccount);
    ui.clear(); enter(ui, "0002"); ui.back();
    ui.openIssueCard(); enter(ui, "9999");
    EXPECT_EQ(ui.getScreen(), Screen::IssueCardAccount);
    ui.clear(); enter(ui, "0002");
    EXPECT_TRUE(ui.isSecretInput());
    enter(ui, "12"); EXPECT_EQ(ui.getScreen(), Screen::IssueCardPin);
    ui.back(); EXPECT_EQ(ui.getScreen(), Screen::IssueCardAccount);
    enter(ui, "0002"); enter(ui, "4321");
    EXPECT_EQ(ui.getMessage(), "Card issued 0002");
    EXPECT_TRUE(ui.getInput().empty());
    EXPECT_EQ(ui.getMessage().find("4321"), std::string::npos);
}

TEST_F(Scenario, ReplenishmentCancellationAndWriteFailureDoNotCreateMoney) {
    const auto file = directory / "state.txt";
    ATM atm({20, 10, 3}, file.string()); ATMInterface ui(atm);
    admin(ui); ui.openReplenish(); ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Replenish);
    ui.changeNotes(1, 1); ui.submit(); ui.back();
    EXPECT_EQ(ui.getMessage(), "Replenishment cancelled");
    EXPECT_EQ(atm.getCash(), 10000);
    ui.back(); ui.openReplenish(); ui.changeNotes(1, 1); ui.submit();
    std::filesystem::create_directory(file.string() + ".tmp");
    ui.submit(); EXPECT_NE(ui.getMessage().find("Cannot write state"), std::string::npos);
    EXPECT_EQ(atm.getCash(), 10000);
}

TEST_F(Scenario, InputBoundsAndNoteLimitsDoNotOverflow) {
    ATM atm; ATMInterface ui(atm);
    login(ui); ui.openWithdraw(); enter(ui, "2147483648");
    EXPECT_EQ(ui.getScreen(), Screen::Withdraw);
    ui.clear(); enter(ui, "0"); EXPECT_EQ(ui.getScreen(), Screen::Withdraw);
    ui.clear(); ui.submit(); EXPECT_EQ(ui.getScreen(), Screen::Withdraw);
    ui.back(); ui.openDeposit();
    ui.changeNotes(-1, 1); ui.changeNotes(3, 1); ui.changeNotes(0, 2);
    for (int i = 0; i < 10001; ++i) ui.changeNotes(0, 1);
    EXPECT_EQ(ui.getNotes()[0], 9999);
    for (int i = 0; i < 10001; ++i) ui.changeNotes(0, -1);
    EXPECT_EQ(ui.getNotes()[0], 0);
    ui.back(); EXPECT_EQ(ui.getDepositTotal(), 0);
}

TEST_F(Scenario, ReceiptCannotOverwriteStateAndExportFailuresAreVisible) {
    const auto file = directory / "state.txt";
    ATM atm({20, 10, 3}, file.string());
    ATMInterface ui(atm, directory / "not-a-directory");
    login(ui); atm.deposit({1, 0, 0});
    const auto id = atm.getHistory().back().getNumber();
    EXPECT_THROW(atm.saveReceipt(id, file.string()), std::invalid_argument);
    EXPECT_THROW(atm.saveReceipt(id, file.string() + ".bak"), std::invalid_argument);
    EXPECT_THROW(atm.saveReceipt(id, file.string() + ".tmp"), std::invalid_argument);
    std::filesystem::create_hard_link(file, directory / "alias.txt");
    EXPECT_THROW(atm.saveReceipt(id, (directory / "alias.txt").string()), std::invalid_argument);
    { std::ofstream out(directory / "not-a-directory"); out << "blocked"; }
    ui.openHistory(); ui.openReceipt(0); ui.saveReceipt();
    EXPECT_FALSE(ui.getMessage().empty());
    ATM restored({0, 0, 0}, file.string());
    restored.insertCard("0001"); ASSERT_TRUE(restored.login("1234"));
    EXPECT_EQ(restored.getBalance(), 1100);
}

TEST_F(Scenario, StateHeaderCashAndBackupValidation) {
    const auto file = directory / "state.txt";
    auto reject = [&](const std::string& text) {
        { std::ofstream out(file); out << text; }
        EXPECT_THROW((ATM({0, 0, 0}, file.string())), std::exception);
    };
    reject("ATM_STATE 2\n0 0 0");
    reject("ATM_STATE 1\n-1 0 0");
    reject("ATM_STATE 1\n2147483647 0 0");
    std::filesystem::remove(file);
    std::filesystem::create_directory(file);
    EXPECT_THROW((ATM({0, 0, 0}, file.string())), std::exception);
    EXPECT_THROW((ATM({std::numeric_limits<int>::max(), 0, 0})), std::overflow_error);
}

TEST_F(Scenario, LongSequencePreservesCashAndAccountConservation) {
    ATM atm; atm.insertCard("0001"); ASSERT_TRUE(atm.login("1234"));
    const int initialDifference = atm.getCash() - atm.getBalance();
    for (int step = 0; step < 300; ++step) {
        const int before = atm.getBalance();
        const int cash = atm.getCash();
        if (step % 4 == 0) {
            atm.deposit({step % 3 + 1, step % 2, 0});
        } else if (step % 4 == 1) {
            atm.withdraw(100);
        } else if (step % 4 == 2) {
            atm.withdraw(100, false);
            EXPECT_EQ(atm.getBalance(), before);
        } else {
            EXPECT_THROW(atm.withdraw(51), std::invalid_argument);
            EXPECT_EQ(atm.getBalance(), before);
            EXPECT_EQ(atm.getCash(), cash);
        }
        EXPECT_EQ(atm.getCash() - atm.getBalance(), initialDifference);
        int counted = 0;
        for (const auto& cassette : atm.getCassettes()) {
            ASSERT_GE(cassette.getCount(), 0);
            counted += cassette.getCount() * cassette.getDenomination();
        }
        EXPECT_EQ(counted, atm.getCash());
    }
    EXPECT_EQ(atm.getHistory().size(), 300u);
    atm.logout();
    EXPECT_FALSE(atm.hasCard());
    EXPECT_THROW(atm.getBalance(), std::logic_error);
}

TEST_F(Scenario, ExhaustedOperationNumbersAndInvalidBackupDoNotChangeState) {
    const auto file = directory / "state.txt";
    { ATM initial({20, 10, 3}, file.string()); }
    std::ifstream in(file);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    const auto pos = text.find("NEXT_OPERATION 1");
    ASSERT_NE(pos, std::string::npos);
    text.replace(pos, std::string("NEXT_OPERATION 1").size(), "NEXT_OPERATION 18446744073709551615");
    { std::ofstream out(file); out << text; }
    ATM exhausted({0, 0, 0}, file.string());
    exhausted.insertCard("0001"); ASSERT_TRUE(exhausted.login("1234"));
    EXPECT_THROW(exhausted.deposit({1, 0, 0}), std::overflow_error);
    EXPECT_EQ(exhausted.getBalance(), 1000);
    EXPECT_TRUE(exhausted.getHistory().empty());
    exhausted.logout();
    std::filesystem::remove(file);
    ATM normal({20, 10, 3}, file.string());
    normal.insertCard("0001"); ASSERT_TRUE(normal.login("1234"));
    std::filesystem::create_directory(file.string() + ".bak");
    EXPECT_THROW(normal.withdraw(100), std::runtime_error);
    EXPECT_EQ(normal.getBalance(), 1000);
}
