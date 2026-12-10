#pragma once

#include <cstdint>
#include <vector>

#include "cpu.hpp"
#include "input.hpp"

void runFrame(CPU& cpu, std::uint32_t instructionBudget, std::vector<InputEvent>& inputQueue);
bool step(CPU& cpu);
