#include "atm_view.h"
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <set>
#include <chrono>

class View : public ::testing::Test {
protected:
    SDL_Surface* surface = nullptr;
    SDL_Renderer* renderer = nullptr;
    ATM atm;
    std::filesystem::path receipts = std::filesystem::temp_directory_path() / ("atm-view-receipts-" + std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    ATMInterface ui{atm, receipts};
    std::vector<Button> buttons;
    std::set<ATMInterface::Screen> screens;
    void SetUp() override {
        surface = SDL_CreateRGBSurfaceWithFormat(0, 800, 720, 32, SDL_PIXELFORMAT_RGBA32);
        ASSERT_NE(surface, nullptr);
        renderer = SDL_CreateSoftwareRenderer(surface);
        ASSERT_NE(renderer, nullptr);
    }
    void TearDown() override { SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface); std::filesystem::remove_all(receipts); }
    void draw(const std::string& snapshot = "") {
        drawATM(renderer, ui, buttons);
        SDL_RenderPresent(renderer);
        screens.insert(ui.getScreen());
        for (const auto& button : buttons) {
            EXPECT_GE(button.area.x, 0); EXPECT_GE(button.area.y, 0);
            EXPECT_LE(button.area.x + button.area.w, 800);
            EXPECT_LE(button.area.y + button.area.h, 720);
        }
        if (const char* path = std::getenv("ATM_ARTIFACT_DIR"); path && !snapshot.empty()) {
            std::filesystem::create_directories(path);
            EXPECT_EQ(SDL_SaveBMP(surface, (std::filesystem::path(path) / (snapshot + ".bmp")).string().c_str()), 0);
        }
    }
    void click(Action action, int value = 0) {
        draw();
        for (const auto& button : buttons) {
            if (button.action == action && button.value == value) {
                SDL_Event event{};
                event.type = SDL_MOUSEBUTTONUP; event.button.button = SDL_BUTTON_LEFT;
                event.button.x = button.area.x + button.area.w / 2;
                event.button.y = button.area.y + button.area.h / 2;
                EXPECT_TRUE(handleEvent(ui, event, buttons));
                draw();
                return;
            }
        }
        FAIL() << "Missing visible button " << static_cast<int>(action);
    }
    void key(SDL_Keycode symbol, bool repeat = false) {
        SDL_Event event{}; event.type = SDL_KEYDOWN;
        event.key.keysym.sym = symbol; event.key.repeat = repeat;
        EXPECT_TRUE(handleEvent(ui, event, buttons)); draw();
    }
    void type(const std::string& text) {
        // SDL_TEXTINPUT carries up to 31 UTF-8 bytes.
        for (std::size_t offset = 0; offset < text.size(); offset += 30) {
            SDL_Event event{}; event.type = SDL_TEXTINPUT;
            const auto part = text.substr(offset, 30);
            std::memcpy(event.text.text, part.c_str(), part.size() + 1);
            EXPECT_TRUE(handleEvent(ui, event, buttons));
        }
        draw();
    }
    void enter(const std::string& text) { type(text); key(SDLK_RETURN); }
    void login() { click(Action::Client); enter("0001"); enter("1234"); }
};

TEST_F(View, AllScreensUseRealSDLButtonsAndKeyboard) {
    draw("01_role");
    click(Action::Admin); draw("02_admin_login");
    enter("bad"); type("admin123"); key(SDLK_RETURN, true);
    EXPECT_EQ(ui.getScreen(), ATMInterface::Screen::AdminLogin);
    key(SDLK_KP_ENTER); draw("03_admin_menu");
    click(Action::CreateClient); enter("Алексей Ёжиков"); draw("04_admin_result"); click(Action::Back);
    click(Action::CreateAccount); enter("0002"); click(Action::Back);
    click(Action::IssueCard); enter("0002"); enter("0123"); click(Action::Back);
    click(Action::Clients); draw("05_clients"); click(Action::Next); click(Action::Previous); click(Action::Back);
    click(Action::Accounts); click(Action::Back);
    click(Action::Cards); click(Action::Back);
    click(Action::Cassettes); click(Action::Back);
    click(Action::Replenish); click(Action::AddNote, 1); click(Action::RemoveNote, 1);
    click(Action::AddNote, 0); click(Action::Submit); click(Action::Back); click(Action::Back);
    click(Action::Replenish); click(Action::AddNote, 0); click(Action::Submit); click(Action::Submit); click(Action::Back);
    click(Action::ReturnCard);
    login(); draw("06_client_menu");
    click(Action::Balance); draw("07_balance"); click(Action::Back);
    click(Action::Deposit); click(Action::AddNote, 1); click(Action::Submit);
    draw("08_confirmation"); click(Action::Submit); draw("09_result"); click(Action::Back);
    click(Action::Withdraw); type("60"); click(Action::Clear);
    click(Action::Digit, 6); click(Action::Digit, 0); type("1"); key(SDLK_BACKSPACE);
    click(Action::Digit, 0); click(Action::Submit); click(Action::Submit); click(Action::CollectCash); click(Action::Back);
    click(Action::History); draw("10_history"); click(Action::Receipt, 0); draw("11_receipt");
    click(Action::SaveReceipt);
    activate(ui, {{0, 0, 1, 1}, Action::Next, 0});
    click(Action::Back); click(Action::Back);
    click(Action::Cassettes); draw("12_cassettes"); click(Action::Back); click(Action::ReturnCard);
    click(Action::Client); enter("0001");
    enter("0000"); enter("0000"); enter("0000"); draw("13_blocked");
    click(Action::ReturnCard);
    EXPECT_EQ(screens.size(), 25u);
    SDL_Event event{}; event.type = SDL_QUIT;
    EXPECT_FALSE(handleEvent(ui, event, buttons));
}

TEST_F(View, InvalidClicksAndKeyboardCancelLeaveMoneyUnchanged) {
    draw(); SDL_Event event{}; event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_RIGHT;
    EXPECT_TRUE(handleEvent(ui, event, buttons));
    event.button.button = SDL_BUTTON_LEFT; event.button.x = 0; event.button.y = 0;
    EXPECT_TRUE(handleEvent(ui, event, buttons));
    EXPECT_EQ(ui.getScreen(), ATMInterface::Screen::Role);
    event.type = SDL_MOUSEMOTION;
    EXPECT_TRUE(handleEvent(ui, event, buttons));
    login(); click(Action::Withdraw); enter("500"); key(SDLK_ESCAPE);
    EXPECT_EQ(atm.getBalance(), 1000);
    EXPECT_EQ(atm.getHistory().back().getResult(), "Cancelled");
    key(SDLK_ESCAPE); key(SDLK_ESCAPE);
    EXPECT_FALSE(atm.hasCard());
}

TEST_F(View, CardAndNoteDraggingAndTakingCashUseTheSameBankingModel) {
    PointerState pointer;
    auto event = [&](Uint32 type, int x, int y) {
        SDL_Event value{};
        value.type = type;
        if (type == SDL_MOUSEMOTION) { value.motion.x = x; value.motion.y = y; }
        else { value.button.button = SDL_BUTTON_LEFT; value.button.x = x; value.button.y = y; }
        EXPECT_TRUE(handleEvent(ui, value, buttons, &pointer));
        drawATM(renderer, ui, buttons, &pointer);
        SDL_RenderPresent(renderer);
    };
    auto drag = [&](int x, int y, int endX, int endY) {
        draw(); event(SDL_MOUSEBUTTONDOWN, x, y);
        event(SDL_MOUSEMOTION, endX, endY); event(SDL_MOUSEBUTTONUP, endX, endY);
        EXPECT_EQ(pointer.item, PointerState::Item::None);
    };
    draw(); click(Action::Client);
    drag(700, 640, 20, 20); // Wrong slot: no session.
    EXPECT_FALSE(atm.hasCard());
    drag(700, 640, 400, 457);
    EXPECT_EQ(ui.getScreen(), ATMInterface::Screen::Pin);
    enter("1234");
    click(Action::Deposit);
    drag(230, 640, 400, 510); // 100 RUB into the cash slot.
    drag(380, 640, 400, 510); // 500 RUB.
    drag(540, 640, 20, 20); // 1000 RUB missed: not accepted.
    EXPECT_EQ(ui.getDepositTotal(), 600);
    EXPECT_EQ(atm.getBalance(), 1000);
    click(Action::Submit); click(Action::Submit);
    EXPECT_EQ(atm.getBalance(), 1600);
    click(Action::Back); click(Action::Withdraw); enter("600"); click(Action::Submit);
    EXPECT_TRUE(ui.hasIssuedCash());
    EXPECT_EQ(ui.getIssuedNotes(), (std::array<int, 3>{1, 1, 0}));
    drag(400, 517, 400, 650);
    EXPECT_FALSE(ui.hasIssuedCash());
    EXPECT_EQ(atm.getBalance(), 1000); // Taking cash must not debit twice.
    EXPECT_EQ(ui.getDetails(), "Cash collected");
    ui.collectCash(); EXPECT_EQ(atm.getBalance(), 1000);
}

TEST_F(View, ClickWithoutDraggingAndLostFocusNeverDuplicateNotes) {
    PointerState pointer;
    login(); click(Action::Deposit);
    SDL_Event event{};
    event.type = SDL_MOUSEBUTTONDOWN; event.button.button = SDL_BUTTON_LEFT;
    event.button.x = 230; event.button.y = 640;
    EXPECT_TRUE(handleEvent(ui, event, buttons, &pointer));
    event.type = SDL_MOUSEBUTTONUP;
    EXPECT_TRUE(handleEvent(ui, event, buttons, &pointer));
    EXPECT_EQ(ui.getNotes()[0], 1); // A click adds only once.
    event.type = SDL_MOUSEBUTTONDOWN;
    EXPECT_TRUE(handleEvent(ui, event, buttons, &pointer));
    event.type = SDL_MOUSEMOTION; event.motion.x = 400; event.motion.y = 510;
    EXPECT_TRUE(handleEvent(ui, event, buttons, &pointer));
    event.type = SDL_WINDOWEVENT; event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    EXPECT_TRUE(handleEvent(ui, event, buttons, &pointer));
    EXPECT_EQ(pointer.item, PointerState::Item::None);
    EXPECT_EQ(ui.getNotes()[0], 1);
    ui.back(); ui.collectCash(); EXPECT_FALSE(ui.hasIssuedCash());
}

TEST_F(View, UnicodeInputKeepsWholeLettersAtTheLengthLimit) {
    ui.chooseAdmin(); enter("admin123"); ui.openCreateClient();
    std::string name;
    for (int i = 0; i < 59; ++i) name += "Ж";
    ui.textInput(name + "a");
    ui.textInput("Я"); // Two-byte letter does not fit in the one remaining byte.
    EXPECT_EQ(ui.getInput(), name + "a");
    draw(); ui.backspace(); EXPECT_EQ(ui.getInput(), name);
    ui.textInput("Я"); EXPECT_EQ(ui.getInput().size(), 120u);
    ui.textInput("Ё"); EXPECT_EQ(ui.getInput().size(), 120u);
    ui.submit(); EXPECT_EQ(ui.getScreen(), ATMInterface::Screen::Message);
}
