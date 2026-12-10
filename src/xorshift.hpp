#pragma once

#include <cstdint>
#include <random>
#include <chrono>

struct Xorshift32 {
    std::uint32_t state;

    static constexpr std::uint32_t FALLBACK_SEED = 0x9E3779B9u;

    static std::uint32_t generateSeed() {
        std::uint32_t seed = 0;

        try {
            seed = std::random_device{}();
        }
        catch (...) {
            seed = static_cast<std::uint32_t>(
                std::chrono::steady_clock::now().time_since_epoch().count()
            );
        }

        return seed == 0 ? FALLBACK_SEED : seed;
    }

    Xorshift32() : Xorshift32(generateSeed()) {}

    explicit Xorshift32(std::uint32_t seed)
        : state(seed == 0 ? FALLBACK_SEED : seed) {}

    void reset(std::uint32_t seed) {
        state = seed == 0 ? FALLBACK_SEED : seed;
    }

    std::uint32_t next() {
        std::uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }

    std::uint8_t nextByte() {
        return static_cast<std::uint8_t>(next() >> 24);
    }
};