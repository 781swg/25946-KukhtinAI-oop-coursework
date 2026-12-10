#include "transaction.h"
#include "bank.h"
#include <gtest/gtest.h>
#include <limits>
#include <sstream>
#include <memory>

TEST(Model, AccountValidationAndMoneyLimits) {
    EXPECT_THROW(Account("", "1"), std::invalid_argument);
    EXPECT_THROW(Account("1", ""), std::invalid_argument);
    EXPECT_THROW(Account("1", "1", -1), std::invalid_argument);
    Account account("1", "2", 100);
    EXPECT_EQ(account.getNumber(), "1");
    EXPECT_EQ(account.getClientNumber(), "2");
    EXPECT_THROW(account.deposit(0), std::invalid_argument);
    EXPECT_THROW(account.deposit(-1), std::invalid_argument);
    EXPECT_THROW(account.withdraw(0), std::invalid_argument);
    EXPECT_THROW(account.withdraw(101), std::invalid_argument);
    EXPECT_THROW(account.deposit(std::numeric_limits<int>::max()), std::overflow_error);
    account.withdraw(100);
    account.deposit(std::numeric_limits<int>::max());
    EXPECT_EQ(account.getBalance(), std::numeric_limits<int>::max());
}

TEST(Model, CardAndClientValidation) {
    EXPECT_THROW(Client("", "Alice"), std::invalid_argument);
    EXPECT_THROW(Client("1", " \t\n"), std::invalid_argument);
    EXPECT_THROW(Card(""), std::invalid_argument);
    EXPECT_THROW(Card("1", ""), std::invalid_argument);
    EXPECT_THROW(Card("1", "1", "12"), std::invalid_argument);
    EXPECT_THROW(Card("1", "1", "abcd"), std::invalid_argument);
    EXPECT_THROW(Card("1", "1", "1234", -1), std::invalid_argument);
    EXPECT_THROW(Card("1", "1", "1234", 4), std::invalid_argument);
    EXPECT_THROW(CashCassette(0, 1), std::invalid_argument);
    EXPECT_THROW(CashCassette(100, -1), std::invalid_argument);
    Card card("123456789", "2", "0123");
    EXPECT_FALSE(card.login("wrong"));
    EXPECT_TRUE(card.login("0123"));
    EXPECT_EQ(card.getRemainingAttempts(), 3);
}

TEST(Model, OperationValidationAndReceiptMask) {
    EXPECT_THROW(Operation(0, "Deposit", 100, "Success", "", "1", 100), std::invalid_argument);
    EXPECT_THROW(Operation(1, "Other", 100, "Success", "", "1", 100), std::invalid_argument);
    EXPECT_THROW(Operation(1, "Deposit", 100, "Other", "", "1", 100), std::invalid_argument);
    EXPECT_THROW(Operation(1, "Deposit", 100, "Success", "", "1", -1), std::invalid_argument);
    EXPECT_THROW(Operation(1, "Deposit", 100, "Success", "", "", 100), std::invalid_argument);
    EXPECT_THROW(Operation(1, "Deposit", 0, "Success", "", "1", 100), std::invalid_argument);
    Operation op(1, "Deposit", 100, "Success", "Accepted", "123456789", 100);
    EXPECT_EQ(op.getCardNumber(), "123456789");
    EXPECT_EQ(op.getMessage(), "Accepted");
    EXPECT_NE(op.receipt().find("****6789"), std::string::npos);
    EXPECT_EQ(op.receipt().find("123456789"), std::string::npos);
}

TEST(Model, PolymorphicTransactionsExecuteDifferentMoneyAlgorithms) {
    Account account("1", "1", 1000);
    std::array<CashCassette, 3> cash{CashCassette(100, 1), CashCassette(500, 1), CashCassette(1000, 1)};
    std::unique_ptr<Transaction> deposit = std::make_unique<DepositTransaction>(std::array<int, 3>{1, 1, 0});
    std::unique_ptr<Transaction> withdraw = std::make_unique<WithdrawTransaction>(600);
    const Transaction* requests[] = {deposit.get(), withdraw.get()};
    EXPECT_EQ(requests[0]->getType(), "Deposit");
    EXPECT_EQ(requests[1]->getType(), "Withdraw");
    EXPECT_EQ(requests[0]->getAmount(), 600);
    EXPECT_EQ(requests[1]->getAmount(), 600);
    requests[0]->apply(account, cash, true);
    EXPECT_EQ(account.getBalance(), 1600);
    EXPECT_EQ(cash[0].getCount(), 2);
    auto issued = requests[1]->apply(account, cash, true);
    EXPECT_EQ(issued, (std::array<int, 3>{1, 1, 0}));
    EXPECT_EQ(account.getBalance(), 1000);
    EXPECT_EQ(cash[0].getCount(), 1);
}

TEST(Model, BankRoundTripAndConstLookup) {
    Bank bank;
    EXPECT_THROW(bank.getCard("missing"), std::invalid_argument);
    EXPECT_THROW(bank.getAccount("missing"), std::invalid_argument);
    const Bank& constBank = bank;
    EXPECT_THROW(constBank.getCard("missing"), std::invalid_argument);
    EXPECT_THROW(constBank.getAccount("missing"), std::invalid_argument);
    EXPECT_EQ(constBank.getCard("0001").getNumber(), "0001");
    EXPECT_EQ(constBank.getAccount("0001").getBalance(), 1000);
    bank.record("0001", "Deposit", 100, "Rejected", "Example");
    std::stringstream stream;
    bank.write(stream);
    Bank restored = Bank::read(stream);
    EXPECT_EQ(restored.getClients()[0].getName(), "Demo client");
    EXPECT_EQ(restored.getAccount("0001").getHistory()[0].getMessage(), "Example");
}

TEST(Model, BankRejectsMalformedSectionsAndReferences) {
    const std::string valid = "CLIENTS 1\n\"0001\" \"Alice\"\nACCOUNTS 1\n\"0001\" \"0001\" 1000 0\nCARDS 1\n\"0001\" \"0001\" \"1234\" 0\nNEXT_OPERATION 1\nEND\n";
    auto reject = [&](std::string value) {
        std::istringstream input(value);
        EXPECT_THROW(Bank::read(input), std::exception) << value;
    };
    for (const auto& value : {"", "OTHER 1", "CLIENTS -1", "CLIENTS 100001", "CLIENTS 1\n\"0002\" \"Alice\""}) reject(value);
    auto replace = [&](const std::string& from, const std::string& to) {
        auto value = valid;
        value.replace(value.find(from), from.size(), to);
        reject(value);
    };
    replace("ACCOUNTS 1", "ACCOUNTS -1");
    replace("\"0001\" \"0001\" 1000 0", "\"0002\" \"0001\" 1000 0");
    replace("\"0001\" \"0001\" 1000 0", "\"0001\" \"9999\" 1000 0");
    replace("1000 0", "-1 0");
    replace("1000 0", "1000 100001");
    replace("1000 0", "1000 1\n1 \"Deposit\" 100 \"Success\" \"ok\" \"0001\" 1100");
    replace("1000 0", "1000 1\n0 \"Deposit\" 100 \"Success\" \"ok\" \"0001\" 1000");
    replace("CARDS 1", "CARDS 2");
    replace("\"0001\" \"0001\" \"1234\"", "\"0002\" \"0001\" \"1234\"");
    replace("\"0001\" \"0001\" \"1234\"", "\"0001\" \"9999\" \"1234\"");
    replace("NEXT_OPERATION 1", "NEXT_OPERATION 0");
    replace("NEXT_OPERATION 1", "NEXT_OPERATION -1");
    replace("NEXT_OPERATION 1", "NEXT_OPERATION abc");
    replace("NEXT_OPERATION 1", "NEXT_OPERATION 99999999999999999999999999999999");
    replace("1000 0", "1000 1\n-1 \"Deposit\" 100 \"Success\" \"ok\" \"0001\" 1000");
    replace("1000 0", "1000 1\n1 \"Deposit\" 1100 \"Success\" \"ok\" \"0001\" 1000");
    replace("1000 0", "1000 1\n1 \"Withdraw\" 2147483647 \"Success\" \"ok\" \"0001\" 1000");
    replace("END", "STOP");
    reject(valid + "extra");
}

TEST(Model, HistoryLimitsAreCheckedBeforeMutation) {
    Account account("1", "1");
    Operation op(1, "Deposit", 0, "Rejected", "Example", "1", 0);
    for (int i = 0; i < 100000; ++i) account.record(op);
    EXPECT_THROW(account.record(op), std::overflow_error);
    EXPECT_EQ(account.getHistory().size(), 100000u);
}
