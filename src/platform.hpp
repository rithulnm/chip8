#pragma once

#include <cstdint>
#include <SDL.h>

#include <array>
#include "constants.hpp"

bool init(SDL_Window*& window, SDL_Renderer*& renderer);
void shutdown(SDL_Window* window, SDL_Renderer* renderer);
void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]);
bool handleEvents(std::array<bool, 16>& keys, std::array<bool, 16>& keyPressed, int& instructionsPerSecond, bool& isPaused, bool& resetRequested);

bool initAudio();
void setSound(bool playing);
void shutdownAudio();
bool showSplash(SDL_Renderer* renderer);
void renderFault(SDL_Renderer* renderer, const char* message);
void syncKeyboardState(std::array<bool, 16>& keys);