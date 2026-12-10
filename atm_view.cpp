#include "atm_view.h"

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cctype>

const SDL_Color dark = {28, 55, 45, 255};
const SDL_Color green = {44, 143, 78, 255};
const SDL_Color light = {231, 241, 230, 255};

void rectangle(SDL_Renderer* renderer, int x, int y, int w, int h, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_Rect area = {x, y, w, h};
    SDL_RenderFillRect(renderer, &area);
}

// Маленький растровый шрифт: каждая буква состоит из сетки 5 на 7 пикселей.
void text(SDL_Renderer* renderer, const std::string& value, int x, int y,
          int scale, SDL_Color color) {
    static const unsigned char font[36][7] = {
        {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
        {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
        {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
        {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17},
        {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
        {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
        {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
        {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
        {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
        {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
        {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
        {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
        {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}
    };
    static const unsigned char cyrillic[33][7] = {
        {14,17,17,31,17,17,17}, {31,16,16,30,17,17,30}, {30,17,17,30,17,17,30},
        {31,16,16,16,16,16,16}, {14,10,10,10,10,31,17}, {31,16,16,30,16,16,31},
        {10,0,31,16,30,16,31}, {21,21,21,14,21,21,21}, {14,17,1,6,1,17,14},
        {17,17,19,21,25,17,17}, {10,4,17,19,21,25,17}, {17,18,20,24,20,18,17},
        {7,9,9,9,9,9,17}, {17,27,21,21,17,17,17}, {17,17,17,31,17,17,17},
        {14,17,17,17,17,17,14}, {31,17,17,17,17,17,17}, {30,17,17,30,16,16,16},
        {14,17,16,16,16,17,14}, {31,4,4,4,4,4,4}, {17,17,17,15,1,17,14},
        {4,14,21,21,21,14,4}, {17,17,10,4,10,17,17}, {18,18,18,18,18,31,1},
        {17,17,17,15,1,1,1}, {21,21,21,21,21,21,31}, {21,21,21,21,21,31,1},
        {24,8,8,14,9,9,14}, {17,17,17,29,21,21,29}, {16,16,16,30,17,17,30},
        {14,17,1,7,1,17,14}, {18,21,21,29,21,21,18}, {15,17,17,15,5,9,17}
    };
    for (std::size_t offset = 0; offset < value.size(); ++offset) {
        unsigned int symbol = static_cast<unsigned char>(value[offset]);
        if ((symbol == 0xD0 || symbol == 0xD1) && offset + 1 < value.size()) {
            symbol = ((symbol & 31) << 6) | (static_cast<unsigned char>(value[++offset]) & 63);
        }
        if (symbol >= 0x430 && symbol <= 0x44F) symbol -= 32;
        if (symbol == 0x451) symbol = 0x401;
        int russian = -1;
        if (symbol >= 0x410 && symbol <= 0x42F) russian = static_cast<int>(symbol - 0x410) + (symbol > 0x415 ? 1 : 0);
        if (symbol == 0x401) russian = 6;
        if (russian >= 0) {
            for (int row = 0; row < 7; ++row)
                for (int col = 0; col < 5; ++col)
                    if (cyrillic[russian][row] & (1 << (4 - col)))
                        rectangle(renderer, x + col * scale, y + row * scale, scale, scale, color);
            x += 6 * scale;
            continue;
        }
        const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
        if (letter == '#') {
            rectangle(renderer, x + scale, y, scale, 7 * scale, color);
            rectangle(renderer, x + 3 * scale, y, scale, 7 * scale, color);
            rectangle(renderer, x, y + 2 * scale, 5 * scale, scale, color);
            rectangle(renderer, x, y + 4 * scale, 5 * scale, scale, color);
        } else if (letter == ':') {
            rectangle(renderer, x + 2 * scale, y + scale, scale, scale, color);
            rectangle(renderer, x + 2 * scale, y + 5 * scale, scale, scale, color);
        } else if (letter == '*') {
            rectangle(renderer, x + scale, y + 2 * scale, 3 * scale, 3 * scale, color);
        } else if (letter == '-') {
            rectangle(renderer, x, y + 3 * scale, 5 * scale, scale, color);
        } else if (letter == '.') {
            rectangle(renderer, x + 2 * scale, y + 6 * scale, scale, scale, color);
        }
        int index = -1;
        if (letter >= 'A' && letter <= 'Z') index = letter - 'A';
        if (letter >= '0' && letter <= '9') index = letter - '0' + 26;
        if (index >= 0) {
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (font[index][row] & (1 << (4 - col))) {
                        rectangle(renderer, x + col * scale, y + row * scale,
                                  scale, scale, color);
                    }
                }
            }
        }
        x += 6 * scale;
    }
}



void wrappedText(SDL_Renderer* renderer, std::string value, int x, int y, int width, SDL_Color color, int maxLines = 3) {
    for (int line = 0; !value.empty() && line < maxLines; ++line) {
        std::size_t end = static_cast<std::size_t>(width);
        if (value.size() <= end) end = value.size();
        else {
            auto space = value.rfind(' ', end);
            if (space != std::string::npos && space > 0) end = space;
        }
        text(renderer, value.substr(0, end), x, y + line * 14, 1, color);
        value.erase(0, end);
        while (!value.empty() && value.front() == ' ') value.erase(0, 1);
    }
}

std::string inputTail(const std::string& value, std::size_t characters) {
    std::size_t start = value.size();
    while (start > 0 && characters-- > 0) {
        --start;
        while (start > 0 && (static_cast<unsigned char>(value[start]) & 0xC0) == 0x80) --start;
    }
    return value.substr(start);
}

void drawATM(SDL_Renderer* renderer, const ATMInterface& ui, std::vector<Button>& buttons, const PointerState* pointer) {
    using Screen = ATMInterface::Screen;
    buttons.clear();
    const SDL_Color paper = {242, 245, 240, 255};
    const SDL_Color red = {158, 48, 48, 255};
    rectangle(renderer, 0, 0, 800, 720, paper);
    rectangle(renderer, 118, 44, 576, 528, dark);
    rectangle(renderer, 106, 32, 576, 528, {205, 216, 206, 255});
    rectangle(renderer, 106, 32, 576, 52, green);
    rectangle(renderer, 130, 106, 528, 320, dark);
    rectangle(renderer, 138, 114, 512, 304, light);

    auto button = [&](int x, int y, int w, int h, const std::string& label, Action action, int value = 0) {
        rectangle(renderer, x + 2, y + 2, w, h, dark);
        rectangle(renderer, x, y, w, h, green);
        const int scale = label.size() * 12 + 12 <= static_cast<std::size_t>(w) ? 2 : 1;
        text(renderer, label, x + (w - static_cast<int>(label.size()) * 6 * scale) / 2,
             y + (h - 7 * scale) / 2, scale, light);
        buttons.push_back({{x, y, w, h}, action, value});
    };
    const Screen screen = ui.getScreen();
    const bool entry = ui.isEntryScreen();
    if (screen == Screen::Role) {
        text(renderer, "WELCOME", 154, 138, 3, dark);
        text(renderer, "SELECT YOUR MODE", 154, 194, 2, dark);
        button(154, 254, 224, 62, "CLIENT", Action::Client);
        button(398, 254, 224, 62, "ADMINISTRATOR", Action::Admin);
    } else if (screen == Screen::AdminMenu) {
        text(renderer, "ADMINISTRATOR", 154, 132, 2, dark);
        button(154, 172, 224, 40, "NEW CLIENT", Action::CreateClient);
        button(398, 172, 224, 40, "OPEN ACCOUNT", Action::CreateAccount);
        button(154, 224, 224, 40, "ISSUE CARD", Action::IssueCard);
        button(398, 224, 224, 40, "REPLENISH", Action::Replenish);
        button(154, 276, 144, 40, "CLIENTS", Action::Clients);
        button(316, 276, 144, 40, "ACCOUNTS", Action::Accounts);
        button(478, 276, 144, 40, "CARDS", Action::Cards);
        button(154, 338, 224, 40, "CASSETTES", Action::Cassettes);
        button(398, 338, 224, 40, "LOGOUT", Action::ReturnCard);
    } else if (screen == Screen::History || screen == Screen::Clients || screen == Screen::Accounts ||
               screen == Screen::Cards || screen == Screen::Cassettes) {
        const std::string heading = screen == Screen::History ? "OPERATION HISTORY" :
            (screen == Screen::Clients ? "CLIENTS" : (screen == Screen::Accounts ? "ACCOUNTS" :
            (screen == Screen::Cards ? "CARDS" : "CASH CASSETTES")));
        text(renderer, heading, 154, 134, 2, dark);
        const auto& rows = ui.getRows();
        if (rows.empty()) text(renderer, "NO RECORDS YET", 154, 192, 2, dark);
        for (std::size_t row = 0; row < 4 && ui.getPage() * 4 + row < rows.size(); ++row) {
            const std::size_t index = ui.getPage() * 4 + row;
            const int y = 178 + static_cast<int>(row) * 40;
            wrappedText(renderer, rows[index], 154, y, screen == Screen::History ? 60 : 76, dark);
            if (screen == Screen::History) button(526, y, 96, 28, "RECEIPT", Action::Receipt, static_cast<int>(index));
        }
        button(154, 350, 112, 36, "BACK", Action::Back);
        button(286, 350, 112, 36, "PREV", Action::Previous);
        button(418, 350, 112, 36, "NEXT", Action::Next);
        text(renderer, std::to_string(ui.getPage() + 1), 560, 362, 2, dark);
    } else if (screen == Screen::Receipt) {
        text(renderer, "OPERATION RECEIPT", 154, 130, 2, dark);
        int y = 164;
        for (const auto& line : ui.getRows()) {
            wrappedText(renderer, line, 154, y, 76, dark);
            y += 22;
        }
        button(154, 356, 224, 32, "HISTORY", Action::Back);
        button(398, 356, 224, 32, "SAVE TXT", Action::SaveReceipt);
        wrappedText(renderer, ui.getMessage(), 154, 390, 76, dark, 2);
    } else if (entry) {
        std::string heading;
        switch (screen) {
            case Screen::Card: heading = "INSERT CARD"; break;
            case Screen::Pin: heading = "ENTER PIN"; break;
            case Screen::Withdraw: heading = "WITHDRAW"; break;
            case Screen::AdminLogin: heading = "ADMIN PASSWORD"; break;
            case Screen::CreateClient: heading = "CLIENT NAME"; break;
            case Screen::CreateAccount: heading = "CLIENT NUMBER"; break;
            case Screen::IssueCardAccount: heading = "ACCOUNT NUMBER"; break;
            case Screen::IssueCardPin: heading = "NEW CARD PIN"; break;
            default: break;
        }
        text(renderer, heading, 154, 134, 2, dark);
        text(renderer, screen == Screen::CreateClient || screen == Screen::AdminLogin ? "TYPE USING KEYBOARD" : "ENTER VALUE THEN PRESS OK", 154, 174, 1, dark);
        rectangle(renderer, 154, 194, 268, 42, dark);
        rectangle(renderer, 157, 197, 262, 36, paper);
        const std::string shown = ui.isSecretInput() ? std::string(ui.getInput().size(), '*') : ui.getInput();
        text(renderer, shown.empty() ? "-" : inputTail(shown, 20), 168, 208, 2, dark);
        if (screen == Screen::Card) text(renderer, "DEMO CARD 0001", 154, 254, 1, dark);
        if (screen == Screen::Pin) text(renderer, "ATTEMPTS LEFT " + std::to_string(ui.getRemainingAttempts()), 154, 254, 1, dark);
        if (screen == Screen::Withdraw) text(renderer, "NOTES 100 500 1000 RUB", 154, 254, 1, dark);
        text(renderer, "KEYBOARD OR KEYPAD", 154, 276, 1, dark);
        for (int i = 0; i < 9; ++i) {
            button(460 + (i % 3) * 56, 176 + (i / 3) * 42, 48, 34, std::to_string(i + 1), Action::Digit, i + 1);
        }
        button(460, 302, 48, 34, "CLR", Action::Clear);
        button(516, 302, 48, 34, "0", Action::Digit, 0);
        button(572, 302, 48, 34, "OK", Action::Submit);
        button(154, 330, 120, 34, "CANCEL", Action::Back);
        button(290, 330, 132, 34, screen == Screen::Card ? "INSERT" : "CONTINUE", Action::Submit);
        wrappedText(renderer, ui.getMessage(), 154, 380, 78, red);
    } else if (screen == Screen::Menu) {
        text(renderer, "SELECT AN OPERATION", 154, 136, 2, dark);
        button(154, 192, 224, 56, "BALANCE", Action::Balance);
        button(398, 192, 224, 56, "WITHDRAW", Action::Withdraw);
        button(154, 260, 224, 48, "DEPOSIT", Action::Deposit);
        button(398, 260, 224, 48, "HISTORY", Action::History);
        button(154, 330, 224, 48, "CASSETTES", Action::Cassettes);
        button(398, 330, 224, 48, "RETURN CARD", Action::ReturnCard);
    } else if (screen == Screen::Balance) {
        text(renderer, "YOUR BALANCE", 154, 136, 2, dark);
        text(renderer, std::to_string(ui.getBalance()) + " RUB", 154, 202, 3, dark);
        button(154, 320, 224, 42, "BACK", Action::Back);
        button(398, 320, 224, 42, "RETURN CARD", Action::ReturnCard);
    } else if ((screen == Screen::Deposit || screen == Screen::Replenish)) {
        text(renderer, screen == Screen::Replenish ? "REPLENISH CASSETTES" : "SELECT NOTES", 154, 134, 2, dark);
        const int denominations[] = {100, 500, 1000};
        for (int i = 0; i < 3; ++i) {
            const int y = 178 + i * 44;
            text(renderer, std::to_string(denominations[i]) + " RUB X " + std::to_string(ui.getNotes()[i]), 154, y + 10, 2, dark);
            button(460, y, 72, 32, "-", Action::RemoveNote, i);
            button(548, y, 72, 32, "ADD", Action::AddNote, i);
        }
        text(renderer, "TOTAL " + std::to_string(ui.getDepositTotal()) + " RUB", 154, 316, 2, dark);
        button(154, 352, 224, 36, "CANCEL", Action::Back);
        button(398, 352, 224, 36, "CONTINUE", Action::Submit);
        wrappedText(renderer, ui.getMessage(), 154, 390, 78, red, 2);
    } else if (screen == Screen::ConfirmDeposit || screen == Screen::ConfirmWithdraw || screen == Screen::ConfirmReplenish) {
        text(renderer, screen == Screen::ConfirmWithdraw ? "CONFIRM WITHDRAWAL" : "CONFIRM NOTES", 154, 136, 2, dark);
        const auto amount = screen == Screen::ConfirmWithdraw ? ui.getAmount() : ui.getDepositTotal();
        text(renderer, std::to_string(amount) + " RUB", 154, 202, 3, dark);
        text(renderer, "MONEY CHANGES ONLY AFTER CONFIRM", 154, 262, 1, dark);
        button(154, 320, 224, 42, "CANCEL", Action::Back);
        button(398, 320, 224, 42, "CONFIRM", Action::Submit);
    } else if (screen == Screen::Message) {
        text(renderer, "OPERATION RESULT", 154, 136, 2, dark);
        wrappedText(renderer, ui.getMessage(), 154, 194, 76, dark);
        text(renderer, ui.getDetails(), 154, 250, 1, dark);
        if (!ui.isAdminMode()) text(renderer, "BALANCE " + std::to_string(ui.getBalance()) + " RUB", 154, 284, 2, dark);
        button(154, 340, 224, 40, "MENU", Action::Back);
        button(398, 340, 224, 40, ui.isAdminMode() ? "LOGOUT" : "RETURN CARD", Action::ReturnCard);
    } else if (screen == Screen::Blocked) {
        text(renderer, "CARD BLOCKED", 154, 136, 3, red);
        wrappedText(renderer, "THREE INCORRECT PIN ATTEMPTS. OTHER CARDS CAN STILL BE USED.", 154, 206, 68, dark);
        button(154, 320, 468, 42, "RETURN CARD", Action::ReturnCard);
    }

    text(renderer, "CARD", 134, 460, 1, dark);
    rectangle(renderer, 218, 444, 440, 26, green);
    rectangle(renderer, 230, 454, 416, 6, dark);
    text(renderer, "CASH", 134, 512, 1, dark);
    rectangle(renderer, 218, 490, 440, 44, dark);
    rectangle(renderer, 230, 498, 416, 6, {128, 148, 130, 255});

    const SDL_Color colors[] = {{193, 188, 153, 255}, {192, 174, 198, 255}, {157, 192, 178, 255}};
    const std::string labels[] = {"100", "500", "1000"};
    for (int i = 0; i < 3; ++i) {
        const int x = 168 + i * 160;
        rectangle(renderer, x + 4, 612, 140, 70, dark);
        rectangle(renderer, x, 608, 140, 70, colors[i]);
        rectangle(renderer, x + 6, 614, 128, 58, light);
        rectangle(renderer, x + 10, 618, 120, 50, colors[i]);
        text(renderer, labels[i], x + 20, 628, 3, dark);
        text(renderer, "RUB", x + 82, 652, 1, dark);
        if ((screen == Screen::Deposit || screen == Screen::Replenish)) buttons.push_back({{x, 608, 140, 70}, Action::AddNote, i});
    }
    if (screen == Screen::Deposit || screen == Screen::Replenish)
        text(renderer, "CLICK NOTES OR DRAG INTO CASH SLOT", 214, 584, 1, dark);
    if (screen == Screen::Card) {
        rectangle(renderer, 658, 608, 118, 70, green);
        text(renderer, "CARD", 672, 620, 2, light);
        text(renderer, ui.getInput().empty() ? "0001" : ui.getInput().substr(0, 16), 666, 650, 1, light);
        text(renderer, "DRAG CARD INTO CARD SLOT", 154, 302, 1, dark);
    }
    if (ui.hasIssuedCash()) {
        button(230, 506, 416, 26, "TAKE CASH OR DRAG DOWN", Action::CollectCash);
    }
    if (pointer && pointer->item != PointerState::Item::None && pointer->moved) {
        const int x = pointer->position.x - 56, y = pointer->position.y - 24;
        rectangle(renderer, x + 3, y + 3, 112, 48, dark);
        rectangle(renderer, x, y, 112, 48, green);
        const std::string label = pointer->item == PointerState::Item::Card ? "CARD" :
            (pointer->item == PointerState::Item::Cash ? "CASH" : std::to_string(pointer->note == 0 ? 100 : pointer->note == 1 ? 500 : 1000));
        text(renderer, label, x + 12, y + 16, 2, light);
    }
}

void activate(ATMInterface& ui, const Button& button) {
    switch (button.action) {
        case Action::CollectCash: ui.collectCash(); break;
        case Action::Client: ui.chooseClient(); break;
        case Action::Admin: ui.chooseAdmin(); break;
        case Action::History: ui.openHistory(); break;
        case Action::Cassettes: ui.openCassettes(); break;
        case Action::Clients: ui.openClients(); break;
        case Action::Accounts: ui.openAccounts(); break;
        case Action::Cards: ui.openCards(); break;
        case Action::CreateClient: ui.openCreateClient(); break;
        case Action::CreateAccount: ui.openCreateAccount(); break;
        case Action::IssueCard: ui.openIssueCard(); break;
        case Action::Replenish: ui.openReplenish(); break;
        case Action::Next: ui.changePage(1); break;
        case Action::Previous: ui.changePage(-1); break;
        case Action::Receipt: ui.openReceipt(static_cast<std::size_t>(button.value)); break;
        case Action::SaveReceipt: ui.saveReceipt(); break;
        case Action::Digit: ui.digit(static_cast<char>('0' + button.value)); break;
        case Action::Clear: ui.clear(); break;
        case Action::Submit: ui.submit(); break;
        case Action::Back: ui.back(); break;
        case Action::ReturnCard: ui.returnCard(); break;
        case Action::Balance: ui.openBalance(); break;
        case Action::Deposit: ui.openDeposit(); break;
        case Action::Withdraw: ui.openWithdraw(); break;
        case Action::AddNote: ui.changeNotes(button.value, 1); break;
        case Action::RemoveNote: ui.changeNotes(button.value, -1); break;
    }
}

bool handleEvent(ATMInterface& ui, const SDL_Event& event, const std::vector<Button>& buttons, PointerState* pointer) {
    using Screen = ATMInterface::Screen;
    if (pointer) {
        auto inside = [](SDL_Point point, SDL_Rect area) { return SDL_PointInRect(&point, &area); };
        if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            *pointer = {};
            pointer->start = pointer->position = {event.button.x, event.button.y};
            if (ui.getScreen() == Screen::Card && inside(pointer->start, {658, 608, 118, 70}))
                pointer->item = PointerState::Item::Card;
            else if (ui.hasIssuedCash() && inside(pointer->start, {230, 506, 416, 26}))
                pointer->item = PointerState::Item::Cash;
            else if (ui.getScreen() == Screen::Deposit || ui.getScreen() == Screen::Replenish) {
                for (int i = 0; i < 3; ++i) {
                    if (inside(pointer->start, {168 + i * 160, 608, 140, 70})) {
                        pointer->item = PointerState::Item::Note;
                        pointer->note = i;
                    }
                }
            }
        } else if (event.type == SDL_MOUSEMOTION && pointer->item != PointerState::Item::None) {
            pointer->position = {event.motion.x, event.motion.y};
            if (std::abs(pointer->position.x - pointer->start.x) > 4 ||
                std::abs(pointer->position.y - pointer->start.y) > 4) pointer->moved = true;
        } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT &&
                   pointer->item != PointerState::Item::None) {
            const SDL_Point end{event.button.x, event.button.y};
            if (pointer->moved) {
                if (pointer->item == PointerState::Item::Card && ui.getScreen() == Screen::Card &&
                    inside(end, {218, 444, 440, 26})) {
                    if (ui.getInput().empty()) ui.textInput("0001");
                    ui.submit();
                } else if (pointer->item == PointerState::Item::Note && inside(end, {218, 490, 440, 44})) {
                    ui.changeNotes(pointer->note, 1);
                } else if (pointer->item == PointerState::Item::Cash && inside(end, {0, 580, 800, 140})) {
                    ui.collectCash();
                }
                *pointer = {};
                return true;
            }
            *pointer = {};
        }
        // Losing focus or pressing Escape cancels a drag without moving money.
        if ((event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) ||
            (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) || event.type == SDL_QUIT) *pointer = {};
    }
    if (event.type == SDL_QUIT) return false;
    if (event.type == SDL_TEXTINPUT) ui.textInput(event.text.text);
    else if (event.type == SDL_KEYDOWN) {
        if ((event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) && !event.key.repeat) ui.submit();
        else if (event.key.keysym.sym == SDLK_BACKSPACE) ui.backspace();
        else if (event.key.keysym.sym == SDLK_ESCAPE && !event.key.repeat) ui.back();
    } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
        const SDL_Point point{event.button.x, event.button.y};
        for (const auto& button : buttons) {
            if (SDL_PointInRect(&point, &button.area)) { activate(ui, button); break; }
        }
    }
    return true;
}
