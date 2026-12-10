#include "atm_interface.h"

#include <gtest/gtest.h>
#include <filesystem>
#include <chrono>

class InterfaceTest : public ::testing::Test {
protected:
    ATM atm;
    ATMInterface ui{atm};
    using Screen = ATMInterface::Screen;
    void SetUp() override { ui.chooseClient(); }
    void type(const std::string& value) {
        for (char digit : value) ui.digit(digit);
    }
    void login() {
        ui.chooseClient();
        type("0001");
        ui.submit();
        ASSERT_EQ(ui.getScreen(), Screen::Pin);
        type("1234");
        ui.submit();
        ASSERT_EQ(ui.getScreen(), Screen::Menu);
    }
};

TEST_F(InterfaceTest, LoginBalanceAndCardReturn) {
    EXPECT_EQ(ui.getScreen(), Screen::Card);
    login();
    ui.openBalance();
    EXPECT_EQ(ui.getScreen(), Screen::Balance);
    EXPECT_EQ(ui.getBalance(), 1000);
    ui.back();
    EXPECT_EQ(ui.getScreen(), Screen::Menu);
    ui.back();
    EXPECT_EQ(ui.getScreen(), Screen::Role);
    EXPECT_FALSE(atm.hasCard());
    EXPECT_THROW(atm.getBalance(), std::logic_error);
}

TEST_F(InterfaceTest, UnknownCardAndEmptyInputDoNotEnterSession) {
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Card);
    EXPECT_FALSE(ui.getMessage().empty());
    type("9999");
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Card);
    EXPECT_FALSE(atm.hasCard());
}

TEST_F(InterfaceTest, ThreeWrongPINsBlockCard) {
    type("0001");
    ui.submit();
    for (int i = 0; i < 3; ++i) { type("0000"); ui.submit(); }
    EXPECT_EQ(ui.getScreen(), Screen::Blocked);
    EXPECT_TRUE(atm.isBlocked());
    ui.back();
    EXPECT_EQ(ui.getScreen(), Screen::Role);
    ui.chooseClient();
    type("0001");
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Blocked);
}

TEST_F(InterfaceTest, IncompletePINDoesNotUseAnAttempt) {
    type("0001");
    ui.submit();
    type("12");
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Pin);
    EXPECT_EQ(ui.getRemainingAttempts(), 3);
    ui.back();
    EXPECT_FALSE(atm.hasCard());
}

TEST_F(InterfaceTest, NumericInputHasLimitsAndCanBeEdited) {
    type("a0001");
    EXPECT_EQ(ui.getInput(), "0001");
    ui.backspace();
    EXPECT_EQ(ui.getInput(), "000");
    ui.digit('1');
    ui.submit();
    type("123456");
    EXPECT_EQ(ui.getInput(), "1234");
    ui.clear();
    EXPECT_TRUE(ui.getInput().empty());
}

TEST_F(InterfaceTest, DepositChangesMoneyOnlyAfterConfirmation) {
    login();
    ui.openDeposit();
    ui.changeNotes(0, -1);
    EXPECT_EQ(ui.getDepositTotal(), 0);
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Deposit);
    ui.changeNotes(0, 1);
    ui.changeNotes(1, 1);
    EXPECT_EQ(ui.getDepositTotal(), 600);
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::ConfirmDeposit);
    EXPECT_EQ(atm.getBalance(), 1000);
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Message);
    EXPECT_EQ(atm.getBalance(), 1600);
    EXPECT_EQ(atm.getCash(), 10600);
    EXPECT_EQ(atm.getHistory().back().getResult(), "Success");
}

TEST_F(InterfaceTest, DepositCanBeCancelledWithoutChangingMoney) {
    login();
    ui.openDeposit();
    ui.changeNotes(2, 1);
    ui.submit();
    ui.back();
    EXPECT_EQ(ui.getScreen(), Screen::Message);
    EXPECT_EQ(atm.getBalance(), 1000);
    EXPECT_EQ(atm.getCash(), 10000);
    EXPECT_EQ(atm.getHistory().back().getResult(), "Cancelled");
}

TEST_F(InterfaceTest, WithdrawalUsesBackendAndShowsIssuedNotes) {
    login();
    ui.openWithdraw();
    type("600");
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::ConfirmWithdraw);
    EXPECT_EQ(atm.getBalance(), 1000);
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Message);
    EXPECT_EQ(ui.getBalance(), 400);
    EXPECT_EQ(ui.getDetails(), "100 X 1   500 X 1   1000 X 0");
}

TEST_F(InterfaceTest, RejectedWithdrawalShowsErrorAndPreservesBalance) {
    login();
    ui.openWithdraw();
    type("150");
    ui.submit();
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Message);
    EXPECT_NE(ui.getMessage().find("multiple of 100"), std::string::npos);
    EXPECT_EQ(atm.getBalance(), 1000);
    EXPECT_EQ(atm.getHistory().back().getResult(), "Rejected");
    ui.back();
    ui.openWithdraw();
    type("1100");
    ui.submit();
    ui.submit();
    EXPECT_NE(ui.getMessage().find("Insufficient account balance"), std::string::npos);
    EXPECT_EQ(atm.getCash(), 10000);
}

TEST_F(InterfaceTest, CancelWithdrawalAndStartAnotherSession) {
    login();
    ui.openWithdraw();
    type("500");
    ui.submit();
    ui.confirmOperation(false);
    EXPECT_EQ(atm.getHistory().back().getResult(), "Cancelled");
    EXPECT_EQ(atm.getBalance(), 1000);
    ui.returnCard();
    EXPECT_TRUE(ui.getInput().empty());
    login();
    EXPECT_EQ(ui.getBalance(), 1000);
}

TEST_F(InterfaceTest, ControlsFromOtherScreensCannotChangeMoney) {
    ui.openDeposit();
    ui.changeNotes(0, 1);
    ui.confirmOperation(true);
    EXPECT_EQ(ui.getScreen(), Screen::Card);
    EXPECT_EQ(ui.getDepositTotal(), 0);
}

TEST_F(InterfaceTest, DifferentCardsShowTheirOwnAccount) {
    ASSERT_TRUE(atm.loginAdmin("admin123"));
    auto client = atm.createClient("Alice");
    auto account = atm.createAccount(client);
    auto card = atm.issueCard(account, "5678");
    atm.logoutAdmin();
    type(card);
    ui.submit();
    type("5678");
    ui.submit();
    EXPECT_EQ(ui.getScreen(), Screen::Menu);
    EXPECT_EQ(ui.getBalance(), 0);
    ui.returnCard();
    login();
    EXPECT_EQ(ui.getBalance(), 1000);
}

TEST(InterfaceStorage, ChangesSurviveRestartAndFileErrorsAreShown) {
    using Screen = ATMInterface::Screen;
    auto root = std::filesystem::temp_directory_path() / ("atm-ui-" + std::to_string(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(root);
    auto path = root / "state.txt";
    {
        ATM atm({20, 10, 3}, path.string());
        ATMInterface ui(atm);
        ui.chooseClient();
        for (char digit : std::string("0001")) ui.digit(digit);
        ui.submit();
        for (char digit : std::string("1234")) ui.digit(digit);
        ui.submit();
        ui.openDeposit();
        ui.changeNotes(0, 1);
        ui.submit();
        ui.submit();
        EXPECT_EQ(ui.getBalance(), 1100);
        ui.back();
        ui.openDeposit();
        ui.changeNotes(0, 1);
        ui.submit();
        std::filesystem::create_directory(path.string() + ".tmp");
        ui.submit();
        EXPECT_EQ(ui.getScreen(), Screen::Message);
        EXPECT_NE(ui.getMessage().find("Cannot write state"), std::string::npos);
        EXPECT_EQ(ui.getBalance(), 1100);
    }
    std::filesystem::remove_all(path.string() + ".tmp");
    {
        ATM restored({0, 0, 0}, path.string());
        restored.insertCard("0001");
        ASSERT_TRUE(restored.login("1234"));
        EXPECT_EQ(restored.getBalance(), 1100);
        EXPECT_EQ(restored.getHistory().size(), 1u);
    }
    std::filesystem::remove_all(root);
}
