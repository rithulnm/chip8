#pragma once

#include <string>
#include <cstdint>
#include "cpu.hpp"


enum class ControlFlowType {
    None,
    Jump,
    Call,
    ConditionalSkip,
    DynamicJump
};

struct ControlFlowInfo {
    ControlFlowType type = ControlFlowType::None;

    std::uint16_t target = 0;

    std::uint16_t nextAddress = 0;
    std::uint16_t skipAddress = 0;
};

ControlFlowInfo getControlFlow(
    std::uint16_t opcode,
    std::uint16_t address,
    const Quirks& quirks
);

std::string disassemble(std::uint16_t opcode, const Quirks& quirks);
