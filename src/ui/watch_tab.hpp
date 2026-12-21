#pragma once

#include <SDL2/SDL.h>
#include "../cpu.hpp"
#include "ui_common.hpp"

void updateWatchValues(const CPU& cpu, WatchState& watchState, Uint32 now);
void drawWatchTab(WatchState& watchState, Uint32 now);
