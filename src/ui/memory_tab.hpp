#pragma once

#include <cstdint>
#include <vector>
#include "ui_common.hpp"
#include "../machine.hpp"
#include "../cpu.hpp"

void drawMemoryTab(const CPU& cpu, Breakpoints& breakpoints, std::uint16_t& selectedMemoryAddress,
                   const std::vector<MemoryHighlight>& memoryHighlights,
                   bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress,
                   int& memoryView);

