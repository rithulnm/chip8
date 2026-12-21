#pragma once

#include <SDL2/SDL.h>
#include "../cpu.hpp"

void updateWatchValues(const CPU& cpu, Uint32 now);
void drawWatchTab(Uint32 now);