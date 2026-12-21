#pragma once

#include <array>
#include "imgui.h"
#include <cstdint>
#include <sstream>
#include <iomanip>
#include <SDL2/SDL.h>
#include <string>
#include "../cpu.hpp"



inline constexpr ImGuiWindowFlags panelFlags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoSavedSettings;

inline std::string hexValue(std::uint32_t value, int width) {
    std::ostringstream stream;

    stream << "0x"
        << std::uppercase
        << std::hex
        << std::setfill('0')
        << std::setw(width)
        << value;

    return stream.str();
}

struct InspectionState {
    bool initialized = false;
    bool followsPC = false;

    std::uint16_t inspectedPC = 0;
    std::uint16_t inspectedOpcode = 0;
};

struct RegisterTrackingState {
    std::array<std::uint16_t, 21> previousValues{};
    std::array<Uint32, 21> changedAt{};
    bool initialized = false;
};

struct MemoryHighlight {
    std::uint16_t address;
    Uint32 startTime;
};


inline void drawRegisterValue(const CPU& cpu, const RegisterTrackingState& registerState,Uint32 now,int index){
    if (registerState.changedAt[index] != 0 && now - registerState.changedAt[index] < 800){
        ImGui::TextColored(
            ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
            "%02X",
            cpu.V[index]
        );
    }
    else {
        ImGui::Text("%02X", cpu.V[index]);
    }
}  

inline void drawSPval(const RegisterTrackingState& registerState, Uint32 now, int index, std::uint16_t value){
    if (registerState.changedAt[index] != 0 && now - registerState.changedAt[index] < 800) {
        ImGui::TextColored(
            ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
            "%04X",
            value
        );
    }
    else {
        ImGui::Text("%04X", value);
    }
}
