#pragma once

#include "../cpu.hpp"
#include "../machine.hpp"
#include "ui_common.hpp"

void drawDisassemblyTab(const CPU& cpu, Breakpoints& breakpoints, DisassemblyState& disassemblyState, 
                        InspectionState& inspection, bool& selectDisassembly);