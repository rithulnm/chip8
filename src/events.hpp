#pragma once

#include "input.hpp"
#include <cstdint>

struct EventControls {
    int instructionsPerSecond = 600;
    bool isPaused = false;
    bool resetRequested = false;
    bool stepBackRequested = false;
    bool stepForwardRequested = false;
};

void syncInputSample(InputSample& sample);

bool handleEvents(InputSample& sample, EventControls& controls);