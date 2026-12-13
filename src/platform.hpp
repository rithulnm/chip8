#pragma once

#include <cstdint>
#include <SDL.h>

#include "constants.hpp"
#include "input.hpp"

bool init(SDL_Window*& window, SDL_Renderer*& renderer);
void shutdown(SDL_Window* window, SDL_Renderer* renderer);

bool initImGui(SDL_Window* window, SDL_Renderer* renderer);
void shutdownImGui();
void beginImGuiFrame();

void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]);


bool handleEvents(inputSample& sample, int& instructionsPerSecond, bool& isPaused, bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested);

bool initAudio();
void setSound(bool playing);
void shutdownAudio();
bool showSplash(SDL_Renderer* renderer);
void renderFault(SDL_Renderer* renderer, const char* message);
