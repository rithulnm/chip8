#include "panels.hpp"
#include "../disassembler.hpp"
#include "../constants.hpp"
#include "ui_common.hpp"

#include "imgui.h"
#include <SDL2/SDL.h>
#include <sstream>
#include <iomanip>


void drawHeaderPanel(const CPU& cpu, bool isPaused){
    ImGui::SetNextWindowPos(ImVec2(12, 12));
    ImGui::SetNextWindowSize(ImVec2(1256, 42));

    ImGui::Begin("Header", nullptr, panelFlags);

    float textY = (ImGui::GetWindowHeight() - ImGui::GetTextLineHeight()) * 0.5f;
    ImGui::SetCursorPosY(textY);

    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "PELIT"
    );

    ImGui::SameLine(120);
    ImGui::Text("CHIP-8 DEBUGGER");

    ImGui::SameLine(350);
    ImGui::TextUnformatted(cpu.presetLabel);

    ImGui::SameLine(1050);

    if (isPaused) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.72f, 0.35f, 1.0f),
            "PAUSED"
        );
    }
    else {
        ImGui::TextColored(
            ImVec4(0.40f, 0.85f, 0.60f, 1.0f),
            "RUNNING"
        );
    }

    ImGui::End();
}

void drawDisplayPanel(const CPU& cpu){
    ImGui::SetNextWindowPos(ImVec2(12, 64));
    ImGui::SetNextWindowSize(ImVec2(760, 408));

    ImGui::Begin("Display", nullptr, panelFlags);

    ImGui::Text("CHIP-8 DISPLAY");
    ImGui::Separator();

    // Get the available space inside the panel.
    ImVec2 available = ImGui::GetContentRegionAvail();

    // Center the display.
    ImVec2 displayPos = ImGui::GetCursorScreenPos();

    displayPos.x += (available.x - WIDTH * DISPLAY_SCALE) / 2.0f;
    displayPos.y += (available.y - HEIGHT * DISPLAY_SCALE) / 2.0f;

    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // Black display background.
    drawList->AddRectFilled(
        displayPos,
        ImVec2(
            displayPos.x + WIDTH * DISPLAY_SCALE,
            displayPos.y + HEIGHT * DISPLAY_SCALE
        ),
        IM_COL32(0, 0, 0, 255)
    );

    // Draw the CHIP-8 pixels.
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (cpu.disp[y][x] == 1) {
                ImVec2 pixelMin(
                    displayPos.x + x * DISPLAY_SCALE,
                    displayPos.y + y * DISPLAY_SCALE
                );

                ImVec2 pixelMax(
                    pixelMin.x + DISPLAY_SCALE,
                    pixelMin.y + DISPLAY_SCALE
                );

                drawList->AddRectFilled(
                    pixelMin,
                    pixelMax,
                    IM_COL32(255, 255, 255, 255)
                );
            }
        }
    }

    ImGui::End();
}

void drawCIPanel(const CPU& cpu, InspectionState& inspection){
    ImGui::SetNextWindowPos(ImVec2(782, 64));
    ImGui::SetNextWindowSize(ImVec2(486, 101));

    ImGui::Begin("Current Instruction", nullptr, panelFlags);

    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "INSTRUCTION"
    );

    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 100.0f);

    if (ImGui::SmallButton(
        inspection.followsPC ? "Unfollow PC" : "Follow PC"
    )) {
        inspection.followsPC = !inspection.followsPC;

        if (inspection.followsPC) {
            inspection.inspectedPC = cpu.pc;
        }
    }

    ImGui::Separator();

    
    // Program counter information
    if (ImGui::BeginTable(
        "InstructionInfo",
        3,
        ImGuiTableFlags_SizingStretchSame
    )) {
        ImGui::TableNextRow();

        // LIVE PC
        ImGui::TableNextColumn();
        ImGui::TextDisabled("LIVE PC");
        ImGui::TextColored(
            ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
            "%s",
            hexValue(cpu.pc, 3).c_str()
        );

        // INSPECTED PC
        ImGui::TableNextColumn();
        ImGui::TextDisabled("INSPECTED PC");
        ImGui::TextColored(
            ImVec4(0.75f, 0.65f, 1.0f, 1.0f),
            "%s",
            hexValue(inspection.inspectedPC, 3).c_str()
        );

        // OPCODE
        ImGui::TableNextColumn();
        ImGui::TextDisabled("OPCODE");
        if (inspection.inspectedPC < MEMORY_SIZE - 1) {
            ImGui::TextColored(
                ImVec4(0.40f, 0.70f, 1.0f, 1.0f),
                "%s",
                hexValue(inspection.inspectedOpcode, 4).c_str()
            );
        }
        else {
            ImGui::TextDisabled("---");
        }

        ImGui::EndTable();
    }

    // Decoded instruction
    ImGui::TextDisabled("DECODED");
    ImGui::SameLine();

    if (inspection.inspectedPC < MEMORY_SIZE - 1) {
        std::string instruction = disassemble(inspection.inspectedOpcode, cpu.quirks);

        ImGui::TextColored(
            ImVec4(0.78f, 0.65f, 1.0f, 1.0f),
            "%s",
            instruction.c_str()
        );
    }
    else {
        ImGui::TextDisabled("Invalid address");
    }

    ImGui::End();
}

void drawRegPanel(const CPU& cpu, const RegisterTrackingState& registerState, Uint32 now){
    ImGui::SetNextWindowPos(ImVec2(782, 172));
    ImGui::SetNextWindowSize(ImVec2(486, 207));

    ImGui::Begin("Registers", nullptr, panelFlags);

    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "REGISTERS"
    );

    ImGui::Separator();

    ImGui::PushStyleVar(
        ImGuiStyleVar_ItemSpacing,
        ImVec2(8.0f, 2.0f)
    );

    ImGui::Columns(2, nullptr, false);

    for (int i = 0; i < 16; i++) {
        drawRegisterValue(cpu, registerState, now, i);

        if (i == 7) {
            ImGui::NextColumn();
        }
    }

    ImGui::Columns(1);

    ImGui::PopStyleVar();

    ImGui::Separator();

    ImGui::TextDisabled("SPECIAL REGISTERS");

    ImGui::TextDisabled("I");
    ImGui::SameLine(35);
    drawSPval(registerState, now, 16, cpu.I);

    ImGui::SameLine(145);

    ImGui::TextDisabled("PC");
    ImGui::SameLine(175);
    drawSPval(registerState, now, 17, cpu.pc);

    ImGui::SameLine(285);

    ImGui::TextDisabled("SP");
    ImGui::SameLine(315);
    drawSPval(registerState, now, 18, cpu.sp);

    ImGui::TextDisabled("DT");
    ImGui::SameLine(35);
    drawSPval(registerState, now, 19, cpu.delayTimer);

    ImGui::SameLine(145);

    ImGui::TextDisabled("ST");
    ImGui::SameLine(175);
    drawSPval(registerState, now, 20, cpu.soundTimer);

    ImGui::Separator();

    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "CALL STACK"
    );

    ImGui::SameLine();

    ImGui::TextDisabled(
        "%u / %zu",
        cpu.sp,
        cpu.stack.size()
    );

    ImGui::Spacing();

    if (cpu.sp == 0) {
        ImGui::TextDisabled("Stack empty");
    }
    else {
        if (ImGui::BeginTable(
            "CallStackTable",
            3,
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchSame
        )) {

            ImGui::TableSetupColumn("POSITION", ImGuiTableColumnFlags_WidthFixed, 65.0f);
            ImGui::TableSetupColumn("RETURN ADDRESS", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("STATUS", ImGuiTableColumnFlags_WidthFixed, 65.0f);

            ImGui::TableHeadersRow();

            for (int i = cpu.sp - 1; i >= 0; i--) {

                ImGui::TableNextRow();

                // Position
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%02d", i);

                // Return address
                ImGui::TableNextColumn();
                ImGui::Text(
                    "%s",
                    hexValue(cpu.stack[i], 3).c_str()
                );

                // Status
                ImGui::TableNextColumn();

                if (i == cpu.sp - 1) {
                    ImGui::TextColored(
                        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
                        "TOP"
                    );
                }
            }

            ImGui::EndTable();
        }
    }
    ImGui::End();
}

void drawStackPanel(const CPU& cpu){
    ImGui::SetNextWindowPos(ImVec2(782, 388));
    ImGui::SetNextWindowSize(ImVec2(486, 84));

    ImGui::Begin("Timers / Stack", nullptr, panelFlags);

    if (ImGui::BeginTable(
        "TimersStackTable",
        2,
        ImGuiTableFlags_SizingStretchSame
    )) {

        //HEADINGS
        ImGui::TableNextRow();

        ImGui::TableNextColumn();
        ImGui::TextColored(
            ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
            "TIMERS"
        );

        ImGui::TableNextColumn();
        ImGui::TextColored(
            ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
            "STACK"
        );

        //SEPARATORS
        ImGui::TableNextRow();

        ImGui::TableNextColumn();
        ImGui::Separator();

        ImGui::TableNextColumn();
        ImGui::Separator();

        //VALUES
        ImGui::TableNextRow();

        ImGui::TableNextColumn();

        ImGui::TextDisabled("DELAY");
        ImGui::SameLine(90);
        ImGui::Text("%u", static_cast<unsigned>(cpu.delayTimer));

        ImGui::TextDisabled("SOUND");
        ImGui::SameLine(90);
        ImGui::Text("%u", static_cast<unsigned>(cpu.soundTimer));

        ImGui::TableNextColumn();

        ImGui::TextDisabled("SP");
        ImGui::SameLine(90);
        ImGui::Text(
            "%u / %d",
            static_cast<unsigned>(cpu.sp),
            STACK_SIZE
        );

        ImGui::TextDisabled("TOP");
        ImGui::SameLine(90);

        if (cpu.sp > 0 && cpu.sp <= STACK_SIZE) {
            ImGui::Text(
                "%s",
                hexValue(cpu.stack[cpu.sp - 1], 3).c_str()
            );
        }
        else {
            ImGui::TextDisabled("Empty");
        }

        ImGui::EndTable();
    }

    ImGui::End();
}