#pragma once

#include <cstdint>

struct InputSample {
    std::uint16_t held = 0;
    std::uint16_t pressed = 0;

    void setHeld(int key) {
        if (key >= 0 && key < 16) {
            held |= static_cast<std::uint16_t>(1u << key);
        }
    }

    void clearHeld(int key) {
        if (key >= 0 && key < 16) {
            held &= static_cast<std::uint16_t>(~(1u << key));
        }
    }

    void markPressed(int key) {
        if (key >= 0 && key < 16) {
            pressed |= static_cast<std::uint16_t>(1u << key);
        }
    }

    bool isHeld(int key) const {
        if (key < 0 || key >= 16) return false;
        return (held & static_cast<std::uint16_t>(1u << key)) != 0;
    }

    bool isPressed(int key) const {
        if (key < 0 || key >= 16) return false;
        return (pressed & static_cast<std::uint16_t>(1u << key)) != 0;
    }

    void clearPressed() {
        pressed = 0;
    }
};