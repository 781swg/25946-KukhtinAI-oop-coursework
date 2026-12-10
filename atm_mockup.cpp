#include "atm_view.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    int result = 0;
    try {
        const auto path = argc > 1 ? std::filesystem::absolute(argv[1]) :
            std::filesystem::absolute(argv[0]).parent_path() / "data" / "atm_state.txt";
        ATM atm({20, 10, 3}, path.string());
        ATMInterface ui(atm, path.parent_path() / "receipts");
        if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
        window = SDL_CreateWindow("Симулятор банкомата", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  800, 720, SDL_WINDOW_SHOWN);
        if (!window) throw std::runtime_error(SDL_GetError());
        renderer = SDL_CreateRenderer(window, -1, 0);
        if (!renderer) throw std::runtime_error(SDL_GetError());
        SDL_RenderSetLogicalSize(renderer, 800, 720);
        SDL_StartTextInput();
        std::vector<Button> buttons;
        PointerState pointer;
        bool running = true;
        // Автоматическая проверка запуска SDL: один кадр и штатное закрытие.
        if (argc > 2 && std::string(argv[2]) == "--smoke-test") {
            SDL_Event quit{};
            quit.type = SDL_QUIT;
            if (SDL_PushEvent(&quit) < 0) throw std::runtime_error(SDL_GetError());
        }
        while (running) {
            drawATM(renderer, ui, buttons, &pointer);
            SDL_RenderPresent(renderer);
            SDL_Event event;
            if (!SDL_WaitEvent(&event)) throw std::runtime_error(SDL_GetError());
            running = handleEvent(ui, event, buttons, &pointer);
        }
        ui.returnCard();
    } catch (const std::exception& error) {
        std::cerr << "Cannot run ATM interface: " << error.what() << '\n';
        result = 1;
    }
    SDL_StopTextInput();
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
