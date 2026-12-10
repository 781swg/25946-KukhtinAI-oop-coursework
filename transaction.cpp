#include "transaction.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
long long totalCash(const std::array<CashCassette, 3>& cassettes) {
    long long total = 0;
    for (const auto& cassette : cassettes)
        total += 1LL * cassette.getDenomination() * cassette.getCount();
    return total;
}
}

long long DepositTransaction::getAmount() const {
    return 100LL * counts[0] + 500LL * counts[1] + 1000LL * counts[2];
}

std::array<int, 3> DepositTransaction::apply(Account& account,
    std::array<CashCassette, 3>& cassettes, bool confirmed) const {
    const long long amount = getAmount();
    for (int count : counts)
        if (count < 0) throw std::invalid_argument("Note count must be non-negative");
    if (amount <= 0) throw std::invalid_argument("Deposit at least one note");
    if (amount > std::numeric_limits<int>::max() - totalCash(cassettes) ||
        amount > std::numeric_limits<int>::max() - account.getBalance())
        throw std::overflow_error("Cash or balance limit exceeded");
    if (confirmed) {
        account.deposit(static_cast<int>(amount));
        for (int i = 0; i < 3; ++i)
            cassettes[i] = CashCassette(cassettes[i].getDenomination(), cassettes[i].getCount() + counts[i]);
    }
    return {};
}

std::array<int, 3> WithdrawTransaction::apply(Account& account,
    std::array<CashCassette, 3>& cassettes, bool confirmed) const {
    if (amount <= 0) throw std::invalid_argument("Amount must be positive");
    if (amount > account.getBalance()) throw std::invalid_argument("Insufficient account balance");
    if (amount > totalCash(cassettes)) throw std::invalid_argument("Insufficient ATM cash");
    if (!confirmed) return {};
    if (amount % 100 != 0) throw std::invalid_argument("Amount must be a multiple of 100");
    const int maxThousands = std::min(amount / 1000, cassettes[2].getCount());
    for (int thousands = maxThousands; thousands >= 0; --thousands) {
        const int rest = amount - thousands * 1000;
        const int fiveHundreds = std::min(rest / 500, cassettes[1].getCount());
        const int hundreds = (rest - fiveHundreds * 500) / 100;
        if (hundreds > cassettes[0].getCount()) continue;
        const std::array<int, 3> notes{hundreds, fiveHundreds, thousands};
        account.withdraw(amount);
        for (int i = 0; i < 3; ++i)
            cassettes[i] = CashCassette(cassettes[i].getDenomination(), cassettes[i].getCount() - notes[i]);
        return notes;
    }
    throw std::invalid_argument("Cannot assemble the amount with available notes");
}
