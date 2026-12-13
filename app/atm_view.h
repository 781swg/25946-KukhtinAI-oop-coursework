#pragma once
#include "atm_interface.h"
#include <SDL.h>
#include <vector>
enum class Action { Client, Admin, Digit, Clear, Submit, Back, ReturnCard, Balance,
    Deposit, Withdraw, AddNote, RemoveNote, History, Cassettes, Clients, Accounts,
    Cards, CreateClient, CreateAccount, IssueCard, Replenish, Next, Previous, Receipt, SaveReceipt, CollectCash };
struct Button { SDL_Rect area; Action action; int value; };
struct PointerState {
    enum class Item { None, Card, Note, Cash };
    Item item = Item::None;
    int note = 0;
    SDL_Point start{}, position{};
    bool moved = false;
};
/// @brief draws the current screen and lists the buttons that can be used
void drawATM(SDL_Renderer* renderer, const ATMInterface& ui, std::vector<Button>& buttons, const PointerState* pointer = nullptr);
void activate(ATMInterface& ui, const Button& button);
/// @brief handles sdl input and returns false when the window closes
bool handleEvent(ATMInterface& ui, const SDL_Event& event, const std::vector<Button>& buttons, PointerState* pointer = nullptr);
