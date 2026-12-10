#pragma once
#include "atm_interface.h"
#include <SDL.h>
#include <vector>

/// Действия кнопок SDL; бизнес-логика находится в ATMInterface и ATM.
enum class Action { Client, Admin, Digit, Clear, Submit, Back, ReturnCard, Balance,
    Deposit, Withdraw, AddNote, RemoveNote, History, Cassettes, Clients, Accounts,
    Cards, CreateClient, CreateAccount, IssueCard, Replenish, Next, Previous, Receipt, SaveReceipt, CollectCash };
/// Геометрия и действие нарисованной кнопки.
struct Button { SDL_Rect area; Action action; int value; };
/// Временное состояние мыши. Перетаскивание не изменяет банковские данные само по себе.
struct PointerState {
    enum class Item { None, Card, Note, Cash };
    Item item = Item::None;
    int note = 0;
    SDL_Point start{}, position{};
    bool moved = false;
};
/// Рисует текущий экран и возвращает области реально доступных кнопок.
void drawATM(SDL_Renderer* renderer, const ATMInterface& ui, std::vector<Button>& buttons, const PointerState* pointer = nullptr);
/// Передаёт действие кнопки контроллеру.
void activate(ATMInterface& ui, const Button& button);
/// Обрабатывает ввод SDL. Возвращает false при закрытии окна.
bool handleEvent(ATMInterface& ui, const SDL_Event& event, const std::vector<Button>& buttons, PointerState* pointer = nullptr);
