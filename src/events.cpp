#include <array>
#include <SDL2/SDL.h>
#include "events.hpp"

#include "imgui.h"
#include <backends/imgui_impl_sdl2.h>

namespace{
    constexpr std::array<SDL_Scancode, 16> keyMap = {
        SDL_SCANCODE_X, // 0x0
        SDL_SCANCODE_1, // 0x1
        SDL_SCANCODE_2, // 0x2
        SDL_SCANCODE_3, // 0x3
        SDL_SCANCODE_Q, // 0x4
        SDL_SCANCODE_W, // 0x5
        SDL_SCANCODE_E, // 0x6
        SDL_SCANCODE_A, // 0x7
        SDL_SCANCODE_S, // 0x8
        SDL_SCANCODE_D, // 0x9
        SDL_SCANCODE_Z, // 0xA
        SDL_SCANCODE_C, // 0xB
        SDL_SCANCODE_4, // 0xC
        SDL_SCANCODE_R, // 0xD
        SDL_SCANCODE_F, // 0xE
        SDL_SCANCODE_V  // 0xF
    };

    int getKey(SDL_Scancode scancode){
        for (int i = 0; i < static_cast<int>(keyMap.size()); ++i){
            if (keyMap[i] == scancode) return i;
        }
        return -1;
    }

}

void syncInputSample(InputSample& sample) {
    const Uint8* keyboard = SDL_GetKeyboardState(nullptr);

    sample.held = 0;
    sample.pressed = 0;

    for (std::size_t i = 0; i < keyMap.size(); ++i){
        if (keyboard[keyMap[i]]) {
            sample.held |= static_cast<std::uint16_t>(1u << i);
        }
    }
}

bool handleEvents(InputSample& sample, EventControls& controls) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev) != 0) {
        ImGui_ImplSDL2_ProcessEvent(&ev);

        if (ev.type == SDL_QUIT) return false;

        bool captureKeyboard = ImGui::GetIO().WantTextInput;//checking input req

        if (ev.type == SDL_KEYDOWN && ev.key.repeat == 0) {

            if (!captureKeyboard) {
                int key = getKey(ev.key.keysym.scancode);

                if (key != -1) {
                    std::uint16_t mask = static_cast<std::uint16_t>(1u << key);

                    sample.held |= mask;
                    sample.pressed |= mask;
                }

                switch (ev.key.keysym.sym) {
                    case SDLK_p:
                        controls.isPaused = !controls.isPaused;
                        break;

                    case SDLK_BACKSPACE:
                        controls.resetRequested = true;
                        break;

                    case SDLK_MINUS:
                        if (controls.instructionsPerSecond > 60)
                            controls.instructionsPerSecond -= 60;
                        break;

                    case SDLK_EQUALS:
                        if (controls.instructionsPerSecond < 6000)
                            controls.instructionsPerSecond += 60;
                        break;

                    case SDLK_LEFTBRACKET:
                        controls.stepBackRequested = true;
                        break;

                    case SDLK_RIGHTBRACKET:
                        controls.stepForwardRequested = true;
                        break;
                }
            }
        }
        else if (ev.type == SDL_KEYUP) {
            int key = getKey(ev.key.keysym.scancode);

            if (key != -1) {
                std::uint16_t mask = static_cast<std::uint16_t>(1u << key);

                sample.held &= static_cast<std::uint16_t>(~mask);
            }
        }
    }

    return true;
}