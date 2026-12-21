#include "disassembly_tab.hpp"
#include "../disassembler.hpp"
#include "../constants.hpp"
#include "ui_common.hpp"

#include "imgui.h"
#include <cstdint>
#include <string>
#include <cstdio>
#include <cstdlib>

namespace {
    void drawBPCondPopup(Breakpoints& breakpoints, DisassemblyState& state){
        if (!ImGui::BeginPopup("BreakpointCondition")) return;
        ImGui::Text(
            "BREAKPOINT  %s",
            hexValue(state.editingBreakpointAddress, 3).c_str()
        );

        ImGui::Separator();

        static const char* registerNames[] = {
            "V0", "V1", "V2", "V3",
            "V4", "V5", "V6", "V7",
            "V8", "V9", "VA", "VB",
            "VC", "VD", "VE", "VF",
            "I", "PC", "SP", "DT", "ST"
        };

        static const char* operatorNames[] = {
            "==", "!=", "<", ">", "<=", ">="
        };

        ImGui::SetNextItemWidth(150.0f);

        ImGui::Combo(
            "Register",
            &state.conditionRegisterIndex,
            registerNames,
            IM_ARRAYSIZE(registerNames)
        );

        ImGui::SetNextItemWidth(150.0f);

        ImGui::Combo(
            "Operator",
            &state.conditionOperator,
            operatorNames,
            IM_ARRAYSIZE(operatorNames)
        );

        ImGui::SetNextItemWidth(150.0f);

        ImGui::InputText(
            "Value (hex)",
            state.conditionValue,
            sizeof(state.conditionValue)
        );

        if (!state.conditionMessage.empty()) {
            ImGui::TextColored(
                ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
                "%s",
                state.conditionMessage.c_str()
            );
        }

        ImGui::Separator();

        if (ImGui::Button("Apply", ImVec2(90.0f, 0.0f))) {

            char* end = nullptr;

            unsigned long value = std::strtoul(
                state.conditionValue,
                &end,
                16
            );

            if (end == state.conditionValue ||
                *end != '\0' ||
                value > 0xFFFF) {

                state.conditionMessage = "Enter a valid 16-bit hexadecimal value.";
            }
            else {
                setBreakpointCondition(
                    breakpoints,
                    state.editingBreakpointAddress,
                    static_cast<std::uint8_t>(state.conditionRegisterIndex),
                    static_cast<ConditionOperator>(state.conditionOperator),
                    static_cast<std::uint16_t>(value)
                );

                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Clear", ImVec2(90.0f, 0.0f))) {
            clearBreakpointCondition(
                breakpoints,
                state.editingBreakpointAddress
            );

            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    void drawBPGutters(std::uint16_t currentAddress, bool hasBP, Breakpoints& breakpoints, DisassemblyState& state){
        ImGui::PushID(static_cast<int>(currentAddress));

        const BPCondition* existingCondition = nullptr;

        for (const auto& c : breakpoints.conditions) {
            if (c.address == currentAddress) {
                existingCondition = &c;
                break;
            }
        }

        const bool hasCondition = existingCondition != nullptr;

        ImVec2 cursor = ImGui::GetCursorScreenPos();
        float radius = 5.0f;

        ImGui::InvisibleButton(
            "Breakpoint",
            ImVec2(28.0f, ImGui::GetTextLineHeight())
        );

        ImVec2 center(
            cursor.x + 14.0f,
            cursor.y + ImGui::GetTextLineHeight() * 0.5f
        );

        ImDrawList* drawList = ImGui::GetWindowDrawList();

        if (hasBP) {
            drawList->AddCircleFilled(
                center,
                radius,
                hasCondition
                    ? IM_COL32(255, 165, 65, 255)
                    : IM_COL32(255, 65, 75, 255)
            );
        }
        else {
            drawList->AddCircle(
                center,
                radius,
                IM_COL32(125, 125, 145, 180),
                0,
                1.5f
            );
        }

        if (ImGui::IsItemHovered()) {
            if (!hasBP) {
                ImGui::SetTooltip(
                    "Add breakpoint\nRight-click to configure"
                );
            }
            else if (hasCondition) {
                ImGui::SetTooltip(
                    "Conditional breakpoint at %s\nRight-click to edit condition",
                    hexValue(currentAddress, 3).c_str()
                );
            }
            else {
                ImGui::SetTooltip(
                    "Unconditional breakpoint at %s\nRight-click to configure condition",
                    hexValue(currentAddress, 3).c_str()
                );
            }
        }

        //left-click
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
            if (hasBP) {
                removeBreakpoint(breakpoints, currentAddress);
            }
            else {
                addBreakpoint(breakpoints, currentAddress);
            }
        }

        //right-click
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {

            if (!hasBP) {
                addBreakpoint(breakpoints, currentAddress);
            }

            state.editingBreakpointAddress = currentAddress;
            state.conditionMessage.clear();

            state.conditionRegisterIndex = 0;
            state.conditionOperator = 0;
            std::snprintf(state.conditionValue, sizeof(state.conditionValue), "00");

            for (const auto& c : breakpoints.conditions) {
                if (c.address == currentAddress) {
                    state.conditionRegisterIndex = c.registerIndex;
                    state.conditionOperator = static_cast<int>(c.operation);

                    std::snprintf(
                        state.conditionValue,
                        sizeof(state.conditionValue),
                        "%X",
                        c.value
                    );

                    break;
                }
            }

            ImGui::OpenPopup("BreakpointCondition");
        }
        drawBPCondPopup(breakpoints, state);

        ImGui::PopID();
    }

}

void drawDisassemblyTab(const CPU& cpu, Breakpoints& breakpoints, DisassemblyState& disassemblyState, InspectionState& inspection, bool& selectDisassembly){
    if (!ImGui::BeginTabItem("Disassembly", nullptr, selectDisassembly ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None)) return;

    selectDisassembly = false;
    ImGui::BeginChild("DisassemblyList", ImVec2(0, 0), false);

    const ImU32 currentPCColor = IM_COL32(90, 55, 145, 100);

    const std::uint32_t romStart = PROGRAM_START;
    const std::uint32_t romEnd = romStart + cpu.romSize;

    if (ImGui::BeginTable(
        "DisassemblyTable",
        5,
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_ScrollY |
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_SizingStretchProp
    )) {

        ImGui::TableSetupColumn(
            "BP", ImGuiTableColumnFlags_WidthFixed, 45.0f
        );

        ImGui::TableSetupColumn(
            "ADDRESS", ImGuiTableColumnFlags_WidthFixed, 100.0f
        );

        ImGui::TableSetupColumn(
            "OPCODE", ImGuiTableColumnFlags_WidthFixed, 100.0f
        );

        ImGui::TableSetupColumn(
            "INSTRUCTION", ImGuiTableColumnFlags_WidthStretch
        );

        ImGui::TableSetupColumn(
            "CONTROL FLOW",
            ImGuiTableColumnFlags_WidthFixed,
            210.0f
        );

        ImGui::TableHeadersRow();

        auto inspectDestination = [&](std::uint16_t destination) {
            if (destination >= MEMORY_SIZE - 1) {
                return;
            }

            disassemblyState.selectedAddress = destination;

            inspection.followsPC = false;
            inspection.inspectedPC = destination;

            inspection.inspectedOpcode = static_cast<std::uint16_t>(
                (cpu.memory[destination] << 8) |
                cpu.memory[destination + 1]
            );

            disassemblyState.scrollToSelectedAddress = destination >= romStart && static_cast<std::uint32_t>(destination) + 1 < romEnd;
        };

        for (std::uint32_t address = romStart; address + 1 < romEnd; address += 2) {
            std::uint16_t opcode = (static_cast<std::uint16_t>(cpu.memory[address]) << 8) | cpu.memory[address + 1];
            std::string instruction = disassemble(opcode, cpu.quirks);

            const auto currentAddress = static_cast<std::uint16_t>(address);

            const bool isCurrentPC = currentAddress == cpu.pc;
            const bool isSelected = currentAddress == disassemblyState.selectedAddress;
            const bool hasBP = hasBreakpoint(breakpoints, currentAddress);

            ControlFlowInfo flow = getControlFlow(opcode, currentAddress, cpu.quirks);

            ImGui::TableNextRow();

            if (isCurrentPC) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, currentPCColor);
            }

            
        //bp gutter and cond editor
        ImGui::TableSetColumnIndex(0);

        drawBPGutters(currentAddress, hasBP, breakpoints, disassemblyState);

        //ADDRESS / SELECTION
        ImGui::TableSetColumnIndex(1);

        std::string addressText = hexValue(address, 3);

        if (isSelected) {
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.38f, 0.23f, 0.58f, 1.0f));
        }

        if (ImGui::Selectable(
            addressText.c_str(),
            isSelected,
            ImGuiSelectableFlags_AllowDoubleClick
        )) {
            disassemblyState.selectedAddress = currentAddress;
        }

        if (ImGui::IsItemHovered() &&
            ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {

            inspection.followsPC = false;
            inspection.inspectedPC = currentAddress;

            inspection.inspectedOpcode = static_cast<std::uint16_t>(
                (cpu.memory[inspection.inspectedPC] << 8) |
                cpu.memory[inspection.inspectedPC + 1]
            );
        }

        if (disassemblyState.scrollToCurrentPC && isCurrentPC) {
            ImGui::SetScrollHereY(0.5f);
            disassemblyState.scrollToCurrentPC = false;
        }

        if (disassemblyState.scrollToSelectedAddress && isSelected) {
            ImGui::SetScrollHereY(0.5f);
            disassemblyState.scrollToSelectedAddress = false;
        }

        if (isSelected) {
            ImGui::PopStyleColor();
        }

        //OPCODE
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("%s", hexValue(opcode, 4).c_str());

        //INSTRUCTION
        ImGui::TableSetColumnIndex(3);

        ImVec4 instructionColor = ImVec4(0.85f, 0.85f, 0.90f, 1.0f);

        if (opcode == 0x00EE) {
            instructionColor = ImVec4(0.40f, 0.85f, 0.60f, 1.0f);
        }
        else {
            switch (flow.type) {
                case ControlFlowType::Jump:
                    instructionColor = ImVec4(0.75f, 0.55f, 1.0f, 1.0f);
                    break;

                case ControlFlowType::Call:
                    instructionColor = ImVec4(0.40f, 0.70f, 1.0f, 1.0f);
                    break;

                case ControlFlowType::ConditionalSkip:
                    instructionColor = ImVec4(1.0f, 0.75f, 0.35f, 1.0f);
                    break;

                case ControlFlowType::DynamicJump:
                    instructionColor = ImVec4(1.0f, 0.55f, 0.35f, 1.0f);
                    break;

                default:
                    break;
            }
        }

        ImGui::TextColored(
            instructionColor,
            "%s",
            instruction.c_str()
        );

        //CONTROL FLOW
        ImGui::TableSetColumnIndex(4);

        ImGui::PushID(static_cast<int>(address));

        switch (flow.type) {

            case ControlFlowType::Jump:
                ImGui::TextDisabled("JP");
                ImGui::SameLine();

                if (ImGui::SmallButton(
                    hexValue(flow.target, 3).c_str()
                )) {
                    inspectDestination(flow.target);
                }
                break;

            case ControlFlowType::Call:
                ImGui::TextDisabled("CALL");
                ImGui::SameLine();

                if (ImGui::SmallButton(
                    hexValue(flow.target, 3).c_str()
                )) {
                    inspectDestination(flow.target);
                }
                break;

            case ControlFlowType::ConditionalSkip:
                ImGui::TextDisabled("NEXT");
                ImGui::SameLine();

                if (ImGui::SmallButton(
                    hexValue(flow.nextAddress, 3).c_str()
                )) {
                    inspectDestination(flow.nextAddress);
                }

                ImGui::SameLine();

                ImGui::TextDisabled("SKIP");
                ImGui::SameLine();

                if (ImGui::SmallButton(
                    hexValue(flow.skipAddress, 3).c_str()
                )) {
                    inspectDestination(flow.skipAddress);
                }
                break;

            case ControlFlowType::DynamicJump:
                ImGui::TextDisabled("DYNAMIC");
                break;

            default:
                ImGui::TextDisabled("-");
                break;
            }

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    ImGui::EndChild();

    ImGui::EndTabItem();
}
