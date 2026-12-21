#pragma once

#include "../cpu.hpp"
#include "../machine.hpp"
#include "ui_common.hpp"

struct DisassemblyState {
    std::uint16_t selectedAddress = 0;
    bool scrollToCurrentPC = false;
    bool scrollToSelectedAddress = false;
};

void drawDisassemblyTab(const CPU& cpu, Breakpoints& breakpoints, DisassemblyState& disassemblyState, 
                        InspectionState& inspection, bool& selectDisassembly);