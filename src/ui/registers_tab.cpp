#include "registers_tab.hpp"

void drawRegistersTab(const CPU& cpu, const RegisterTrackingState& registerState, Uint32 now){
    if (ImGui::BeginTabItem("Registers")) {
        //general registers
        ImGui::TextColored(
            ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
            "GENERAL REGISTERS"
        );

        ImGui::PushStyleVar(
            ImGuiStyleVar_CellPadding,
            ImVec2(10.0f, 5.0f)
        );

        if (ImGui::BeginTable(
            "RegisterTable",
            4,
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_BordersOuter |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchSame
        )) {

            for (int i = 0; i < 16; i += 4) {

                ImGui::TableNextRow();
                

                ImGui::TableNextColumn();
                ImGui::TextDisabled("V%X", i);
                ImGui::SameLine();
                drawRegisterValue(cpu, registerState, now, i);

                ImGui::TableNextColumn();
                ImGui::TextDisabled("V%X", i + 1);
                ImGui::SameLine();
                drawRegisterValue(cpu, registerState, now, i+1);

                ImGui::TableNextColumn();
                ImGui::TextDisabled("V%X", i + 2);
                ImGui::SameLine();
                drawRegisterValue(cpu, registerState, now, i+2);

                ImGui::TableNextColumn();
                ImGui::TextDisabled("V%X", i + 3);
                ImGui::SameLine();
                drawRegisterValue(cpu, registerState, now, i+3);
                
            }

            ImGui::EndTable();
        }
        ImGui::PopStyleVar();


        ImGui::Separator();

        // SPECIAL REGISTERS
        ImGui::TextColored(
            ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
            "SPECIAL REGISTERS"
        );

        ImGui::Spacing();


        if (ImGui::BeginTable(
            "SpecialRegisters",
            5,
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_BordersOuter |
            ImGuiTableFlags_SizingStretchSame
        )) {

            ImGui::TableNextRow();

            // PC
            ImGui::TableNextColumn();
            ImGui::TextDisabled("PC");
            ImGui::SameLine();
            drawSPval(registerState, now, 17, cpu.pc);

            // I
            ImGui::TableNextColumn();
            ImGui::TextDisabled("I");
            ImGui::SameLine();
            drawSPval(registerState, now, 16, cpu.I);

            // SP
            ImGui::TableNextColumn();
            ImGui::TextDisabled("SP");
            ImGui::SameLine();
            drawSPval(registerState, now, 18, cpu.sp);

            // DelayTimer
            ImGui::TableNextColumn();
            ImGui::TextDisabled("DT");
            ImGui::SameLine();
            drawSPval(registerState, now, 19, cpu.delayTimer);
            // ST
            ImGui::TableNextColumn();
            ImGui::TextDisabled("ST");
            ImGui::SameLine();
            drawSPval(registerState, now, 20, cpu.soundTimer);

            ImGui::EndTable();
        }
        ImGui::Separator();

        //TIMERS
        ImGui::Text("Timers");

        if (ImGui::BeginTable(
            "TimerTable",
            2,
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_SizingStretchSame
        )) {

            ImGui::TableNextColumn();
            ImGui::TextDisabled("DELAY TIMER");
            ImGui::Text("%02X", cpu.delayTimer);

            ImGui::TableNextColumn();
            ImGui::TextDisabled("SOUND TIMER");
            ImGui::Text("%02X", cpu.soundTimer);

            ImGui::EndTable();
        }

        ImGui::Separator();

        //STACK
        ImGui::Text("Stack");

        ImGui::TextDisabled(
            "Occupied: %u / %d",
            static_cast<unsigned>(cpu.sp),
            STACK_SIZE
        );

        if (ImGui::BeginTable(
            "StackTable",
            3,
            ImGuiTableFlags_Borders |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchSame
        )) {

            ImGui::TableSetupColumn("INDEX");
            ImGui::TableSetupColumn("RETURN ADDRESS");
            ImGui::TableSetupColumn("STATUS");

            ImGui::TableHeadersRow();

            for (int i = 0; i < STACK_SIZE; i++) {

                ImGui::TableNextRow();

                const bool occupied = i < cpu.sp;

                const bool isTop =
                    cpu.sp > 0 && i == cpu.sp - 1;

                if (isTop) {
                    ImGui::TableSetBgColor(
                        ImGuiTableBgTarget_RowBg0,
                        IM_COL32(90, 55, 145, 130)
                    );
                }

                ImGui::TableNextColumn();
                ImGui::Text("%02d", i);

                ImGui::TableNextColumn();

                if (occupied) {
                    ImGui::Text(
                        "%s",
                        hexValue(cpu.stack[i], 3).c_str()
                    );
                }
                else {
                    ImGui::TextDisabled("---");
                }

                ImGui::TableNextColumn();

                if (isTop) {
                    ImGui::TextColored(
                        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
                        "TOP"
                    );
                }
                else if (occupied) {
                    ImGui::Text("USED");
                }
                else {
                    ImGui::TextDisabled("EMPTY");
                }
            }

            ImGui::EndTable();
        }

        ImGui::EndTabItem();
    
    }
}