#pragma once

#include <cstdint>
#include <SDL.h>
#include "cpu.hpp"
#include "constants.hpp"
#include "input.hpp"
#include "machine.hpp"


bool init(SDL_Window*& window, SDL_Renderer*& renderer);
void shutdown(SDL_Window* window, SDL_Renderer* renderer);

bool initImGui(SDL_Window* window, SDL_Renderer* renderer);
void shutdownImGui();
void beginImGuiFrame(const CPU& cpu, Breakpoints& breakpoints, const History& history, 
    std::uint16_t& selectedAddress, std::uint16_t& selectedMemoryAddress, bool& isPaused, 
    bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested, int& instructionsPerSecond,
    bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress);

void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]);


bool handleEvents(inputSample& sample, int& instructionsPerSecond, bool& isPaused, bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested);

bool initAudio();
void setSound(bool playing);
void shutdownAudio();
bool showSplash(SDL_Renderer* renderer);
void renderFault(SDL_Renderer* renderer, const char* message);

