#pragma once

#include <cstdint>

struct InputEvent {
    std::uint64_t frame;
    std::uint8_t key;
    bool pressed;
};

