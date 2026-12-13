#pragma once

#include <string>
#include <cstdint>
#include "cpu.hpp"

std::string disassemble(std::uint16_t opcode, const Quirks& quirks);