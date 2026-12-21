#pragma once

#include <array>
#include "imgui.h"
#include <cstdint>
#include <sstream>
#include <iomanip>
#include <vector>
#include <cstddef>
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

enum class WatchType {
    Register,
    Memory
};


struct DisassemblyState {
    std::uint16_t selectedAddress = 0;
    bool scrollToCurrentPC = false;
    bool scrollToSelectedAddress = false;

    std::uint16_t editingBreakpointAddress = 0;
    std::string conditionMessage;
    int conditionRegisterIndex = 0;
    int conditionOperator = 0;
    char conditionValue[16] = "00";
};


struct WatchEntry {
    std::string label;
    WatchType type;
    std::uint16_t index;
    std::uint16_t value = 0;
    std::uint16_t previousValue = 0;
    Uint32 changedAt = 0;
    bool initialized = false;
};

struct WatchState {
    std::vector<WatchEntry> watches;
    char watchInput[16] = "";
    std::string watchMessage;
};

struct UIState {
    DisassemblyState disassembly;
    InspectionState inspection;
    RegisterTrackingState registers;
    WatchState watch;

    std::vector<MemoryHighlight> memoryHighlights;
    std::size_t previousHistoryCursor = 0;
    std::uint16_t previousPC = 0;
    bool previousPCInitialized = false;
    bool historyCursorInitialized = false;
    bool firstTabSelection = true;
    int memoryView = 0;
};



inline void resetUIState(UIState& ui) {
    ui = UIState{};
}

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
