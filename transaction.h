#pragma once

#include "account.h"
#include "cash_cassette.h"
#include <array>

/** @brief Абстрактная банковская транзакция (паттерн «Команда»).
 * ATM вызывает apply() через ссылку на базовый класс. Наследники определяют
 * проверки и изменение денег; журнал и сохранение остаются ответственностью ATM.
 */
class Transaction {
public:
    virtual ~Transaction() = default;
    /// Название для журнала операций.
    virtual std::string getType() const = 0;
    /// Сумма запроса, включая некорректную сумму для журнала отказов.
    virtual long long getAmount() const = 0;
    /// Проверяет запрос и меняет только переданные данные при confirmed=true.
    virtual std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const = 0;
};

/** @brief Внесение купюр: увеличивает баланс и содержимое кассет. */
class DepositTransaction final : public Transaction {
private:
    std::array<int, 3> counts;
public:
    explicit DepositTransaction(const std::array<int, 3>& counts) : counts(counts) {}
    std::string getType() const override { return "Deposit"; }
    long long getAmount() const override;
    std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const override;
};

/** @brief Снятие: проверяет остатки и подбирает точный набор купюр. */
class WithdrawTransaction final : public Transaction {
private:
    int amount;
public:
    explicit WithdrawTransaction(int amount) : amount(amount) {}
    std::string getType() const override { return "Withdraw"; }
    long long getAmount() const override { return amount; }
    std::array<int, 3> apply(Account& account,
        std::array<CashCassette, 3>& cassettes, bool confirmed) const override;
};
