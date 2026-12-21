#pragma once

#include <cstdint>
#include <SDL2/SDL.h>
#include "cpu.hpp"
#include "events.hpp"
#include "machine.hpp"
#include "ui/ui_common.hpp"


bool initImGui(SDL_Window* window, SDL_Renderer* renderer);
void shutdownImGui();
void beginImGuiFrame(const CPU& cpu, Breakpoints& breakpoints, const History& history, 
    std::uint16_t& selectedMemoryAddress, EventControls& controls,
    bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress, UIState& uiState);
void finishImGuiFrame(SDL_Renderer* renderer);
void render(SDL_Renderer* renderer);