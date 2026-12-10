#pragma once

#include "bank.h"
#include "cash_cassette.h"
#include "transaction.h"
#include <array>

/** @brief Банкомат: авторизация, права, транзакции и сохранение единого снимка. */
class ATM {
private:
    Bank bank;
    std::array<CashCassette, 3> cassettes;
    std::string currentCard;
    bool authenticated = false;
    bool administrator = false;
    std::string stateFile;

    void requireLogin() const;
    void requireAdmin() const;
    int cashTotal() const;
    Account& activeAccount();
    const Account& activeAccount() const;
    std::array<int, 3> execute(const Transaction& transaction, bool confirmed);
    void saveState() const;
    void commit(ATM updated);

public:
    /// Создаёт банкомат или загружает снимок; повреждённый файл вызывает исключение.
    explicit ATM(const std::array<int, 3>& counts = {20, 10, 3}, const std::string& stateFile = "");
    /// Вставляет зарегистрированную карту по её номеру; данные PIN берутся из банка.
    void insertCard(const Card& card);
    /// Начинает клиентский сеанс; запрещено при активной карте или администраторе.
    void insertCard(const std::string& number);
    /// Возвращает карту и сбрасывает авторизацию, сохраняя блокировку и историю.
    void ejectCard();
    /// Проверяет наличие вставленной карты.
    bool hasCard() const;
    /// Проверяет PIN и сохраняет число ошибок; после трёх ошибок карта блокируется.
    bool login(const std::string& pin);
    /// Завершает клиентское обслуживание с возвратом карты.
    void logout();
    /// Возвращает баланс только после успешного ввода PIN.
    int getBalance() const;
    /// Возвращает общую сумму наличных в авторизованном сеансе.
    int getCash() const;
    /// Возвращает число оставшихся попыток PIN для вставленной карты.
    int getRemainingAttempts() const;
    /// Проверяет блокировку вставленной карты.
    bool isBlocked() const;
    /// Даёт остатки купюр клиенту или администратору после входа.
    const std::array<CashCassette, 3>& getCassettes() const;
    /// Возвращает журнал только активного счёта.
    const std::vector<Operation>& getHistory() const;
    /// Вносит купюры {100, 500, 1000}; при false записывает отмену без движения денег.
    void deposit(const std::array<int, 3>& counts, bool confirmed = true);
    /// Выдаёт точный набор купюр; при ошибке сохраняет отказ, деньги не меняет.
    std::array<int, 3> withdraw(int amount, bool confirmed = true);
    /// Формирует чек только операции активного счёта; чужой номер вызывает исключение.
    std::string getReceipt(unsigned long long operationNumber) const;
    /// Сохраняет чек; запрещает перезапись файла состояния и его резервных путей.
    void saveReceipt(unsigned long long operationNumber, const std::string& path) const;

    /// Проверяет учебный пароль; вход с вставленной картой запрещён.
    bool loginAdmin(const std::string& password);
    /// Завершает административный сеанс.
    void logoutAdmin();
    /// Реестр клиентов, доступный только администратору.
    const std::vector<Client>& getClients() const;
    /// Реестр счетов, доступный только администратору.
    const std::vector<Account>& getAccounts() const;
    /// Реестр карт без раскрытия PIN, доступный только администратору.
    const std::vector<Card>& getCards() const;
    /// Создаёт клиента и сохраняет его; возвращает уникальный номер.
    std::string createClient(const std::string& name);
    /// Открывает нулевой счёт существующему клиенту.
    std::string createAccount(const std::string& clientNumber);
    /// Выпускает карту к счёту с PIN из четырёх цифр.
    std::string issueCard(const std::string& accountNumber, const std::string& pin);
    /// Пополняет кассеты администратором, не меняя клиентские балансы.
    void replenish(const std::array<int, 3>& counts);
};
