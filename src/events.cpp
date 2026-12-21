#include <SDL.h>
#include "events.hpp"

#include "imgui.h"
#include <backends/imgui_impl_sdl2.h>

namespace{
    int getKey(SDL_Keycode key){
        switch (key) {
            case SDLK_1: return 0x1;
            case SDLK_2: return 0x2;
            case SDLK_3: return 0x3;
            case SDLK_4: return 0xC;

            case SDLK_q: return 0x4;
            case SDLK_w: return 0x5;
            case SDLK_e: return 0x6;
            case SDLK_r: return 0xD;

            case SDLK_a: return 0x7;
            case SDLK_s: return 0x8;
            case SDLK_d: return 0x9;
            case SDLK_f: return 0xE;

            case SDLK_z: return 0xA;
            case SDLK_x: return 0x0;
            case SDLK_c: return 0xB;
            case SDLK_v: return 0xF;

            default: return -1;
        }
    }
}

void syncInputSample(inputSample& sample) {
    const Uint8* keyboard = SDL_GetKeyboardState(nullptr);

    sample.held = 0;
    sample.pressed = 0;

    const SDL_Scancode keyMap[16] = {
        SDL_SCANCODE_X, // 0
        SDL_SCANCODE_1, // 1
        SDL_SCANCODE_2, // 2
        SDL_SCANCODE_3, // 3
        SDL_SCANCODE_Q, // 4
        SDL_SCANCODE_W, // 5
        SDL_SCANCODE_E, // 6
        SDL_SCANCODE_A, // 7
        SDL_SCANCODE_S, // 8
        SDL_SCANCODE_D, // 9
        SDL_SCANCODE_Z, // A
        SDL_SCANCODE_C, // B
        SDL_SCANCODE_4, // C
        SDL_SCANCODE_R, // D
        SDL_SCANCODE_F, // E
        SDL_SCANCODE_V  // F
    };

    for (int i = 0; i < 16; i++) {
        if (keyboard[keyMap[i]]) {
            sample.held |= static_cast<std::uint16_t>(1u << i);
        }
    }
}

bool handleEvents(inputSample& sample, EventControls& controls) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev) != 0) {
        ImGui_ImplSDL2_ProcessEvent(&ev);

        if (ev.type == SDL_QUIT) return false;

        bool captureKeyboard = ImGui::GetIO().WantTextInput;//checking input req

        if (ev.type == SDL_KEYDOWN && ev.key.repeat == 0) {

            if (!captureKeyboard) {
                int key = getKey(ev.key.keysym.sym);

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
            int key = getKey(ev.key.keysym.sym);

            if (key != -1) {
                std::uint16_t mask = static_cast<std::uint16_t>(1u << key);

                sample.held &= static_cast<std::uint16_t>(~mask);
            }
        }
    }

    return true;
}