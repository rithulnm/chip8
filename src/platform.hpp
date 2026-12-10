#pragma once

#include <cstdint>
#include <vector>
#include <SDL.h>

#include <array>
#include "constants.hpp"
#include "input.hpp"

bool init(SDL_Window*& window, SDL_Renderer*& renderer);
void shutdown(SDL_Window* window, SDL_Renderer* renderer);
void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]);

bool handleEvents(
    std::vector<InputEvent>& inputQueue,
    std::uint64_t targetFrame,
    int& instructionsPerSecond,
    bool& isPaused,
    bool& resetRequested
);

bool initAudio();
void setSound(bool playing);
void shutdownAudio();
bool showSplash(SDL_Renderer* renderer);
void renderFault(SDL_Renderer* renderer, const char* message);
