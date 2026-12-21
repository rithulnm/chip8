#include "memory_tab.hpp"

void drawMemoryTab(const CPU& cpu, Breakpoints& breakpoints, std::uint16_t& selectedMemoryAddress, const std::vector<MemoryHighlight>& memoryHighlights,
                    bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress){
    if (!ImGui::BeginTabItem("Memory")) return;

    static int memoryView = 0;
    bool jumpToSelection = false;

    auto drawToolbarButton = [&](const char* label, float width, bool active, int view) {
        ImGui::PushStyleVar(
            ImGuiStyleVar_FrameBorderSize,
            active ? 1.0f : 0.0f
        );

        ImGui::PushStyleColor(
            ImGuiCol_Button,
            active
                ? ImVec4(0.42f, 0.26f, 0.65f, 1.0f)
                : ImVec4(0.14f, 0.12f, 0.19f, 1.0f)
        );

        ImGui::PushStyleColor(
            ImGuiCol_ButtonHovered,
            ImVec4(0.50f, 0.32f, 0.72f, 1.0f)
        );

        ImGui::PushStyleColor(
            ImGuiCol_ButtonActive,
            ImVec4(0.35f, 0.21f, 0.52f, 1.0f)
        );

        ImGui::PushStyleColor(
            ImGuiCol_Border,
            ImVec4(0.75f, 0.55f, 1.0f, 1.0f)
        );

        ImGui::PushStyleColor(
            ImGuiCol_Text,
            active
                ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f)
                : ImVec4(0.76f, 0.74f, 0.83f, 1.0f)
        );

        bool clicked = ImGui::Button(label, ImVec2(width, 29.0f));

        ImGui::PopStyleColor(5);
        ImGui::PopStyleVar();

        if (clicked && view >= 0) {
            memoryView = view;
            jumpToSelection = true;
        }

        return clicked;
    };

    auto drawToolbarLabel = [&](const char* label) {
        ImVec2 textSize = ImGui::CalcTextSize(label);
        ImVec2 pos = ImGui::GetCursorScreenPos();

        pos.y += (29.0f - textSize.y) * 0.5f;

        ImGui::GetWindowDrawList()->AddText(
            pos,
            ImGui::GetColorU32(ImGuiCol_TextDisabled),
            label
        );

        ImGui::Dummy(ImVec2(textSize.x, 29.0f));
    };

//MEMORY VIEW

    drawToolbarLabel("VIEW");
    ImGui::SameLine(55);

    drawToolbarButton("All Memory", 105.0f, memoryView == 0, 0);
    ImGui::SameLine(0, 5);

    drawToolbarButton("ROM", 58.0f, memoryView == 1, 1);
    ImGui::SameLine(0, 5);

    drawToolbarButton("Interpreter", 105.0f, memoryView == 2, 2);

    //navigation
    ImGui::SameLine(0, 18);
    ImGui::TextDisabled("|");
    ImGui::SameLine(0, 15);

    drawToolbarLabel("NAVIGATE");
    ImGui::SameLine(0, 10);

    if (drawToolbarButton("Go to PC", 85.0f, false, -1)) {
        selectedMemoryAddress = cpu.pc;
        jumpToSelection = true;
    }

    ImGui::SameLine(0, 5);

    if (drawToolbarButton("Go to I", 80.0f, false, -1)) {
        selectedMemoryAddress = cpu.I;
        jumpToSelection = true;
    }

    //memory range vis
    std::uint32_t viewStart = 0;
    std::uint32_t viewEnd = MEMORY_SIZE;

    if (memoryView == 1) {
        viewStart = PROGRAM_START;
        viewEnd = PROGRAM_START + cpu.romSize;

        if (viewEnd > MEMORY_SIZE) {
            viewEnd = MEMORY_SIZE;
        }
    }
    else if (memoryView == 2) {
        viewStart = 0;
        viewEnd = PROGRAM_START;
    }

    if (viewEnd > viewStart) {
        if (selectedMemoryAddress < viewStart ||
            selectedMemoryAddress >= viewEnd) {

            selectedMemoryAddress =
                static_cast<std::uint16_t>(viewStart);

            jumpToSelection = true;
        }
    }

    ImGui::Separator();

    //Memory grid
    float availableWidth = ImGui::GetContentRegionAvail().x;
    float gridWidth = availableWidth * 0.78f;

    ImGui::BeginChild(
        "MemoryGridPanel",
        ImVec2(gridWidth, 0),
        false
    );

    std::uint32_t firstRow = viewStart & ~15u;

    ImGui::PushStyleVar(
        ImGuiStyleVar_CellPadding,
        ImVec2(6.0f, 5.0f)
    );

    if (ImGui::BeginTable(
        "MemoryTable",
        17,
        ImGuiTableFlags_BordersInnerV |
        ImGuiTableFlags_BordersOuterV |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_ScrollY |
        ImGuiTableFlags_ScrollX |
        ImGuiTableFlags_SizingFixedFit
    )) {

        ImGui::TableSetupColumn(
            "ADDRESS",
            ImGuiTableColumnFlags_WidthFixed,
            88.0f
        );

        for (int i = 0; i < 16; i++) {
            char columnName[3];

            std::snprintf(
                columnName,
                sizeof(columnName),
                "%02X",
                i
            );

            ImGui::TableSetupColumn(
                columnName,
                ImGuiTableColumnFlags_WidthFixed,
                40.0f
            );
        }

        ImGui::TableHeadersRow();

        for (std::uint32_t row = firstRow; row < viewEnd; row += 16) {
            ImGui::TableNextRow();

            //Address columns
            ImGui::TableSetColumnIndex(0);

            ImGui::TextColored(
                ImVec4(0.70f, 0.60f, 0.90f, 1.0f),
                "%s",
                hexValue(row, 3).c_str());

            //Hex columns
            for (int column = 0; column < 16; column++) {
                std::uint32_t address = row + column;

                ImGui::TableSetColumnIndex(column + 1);

                if (address < viewStart || address >= viewEnd){
                    ImGui::TextDisabled("--");
                    continue;
                }

                std::uint16_t currentAddress =
                    static_cast<std::uint16_t>(address);

                std::uint8_t value = cpu.memory[address];

                bool hasWriteBreakpoint =
                    hasMemoryWriteBreakpoint(breakpoints, currentAddress);

                bool isSelected =
                    currentAddress == selectedMemoryAddress;

                bool isPC =
                    currentAddress == cpu.pc;

                bool isI =
                    currentAddress == cpu.I;

                float changeAlpha = 0.0f;

                for (const auto& highlight : memoryHighlights) {
                    if (highlight.address == currentAddress) {
                        Uint32 elapsed = SDL_GetTicks() - highlight.startTime;

                        if (elapsed < 800) {
                            changeAlpha = 130.0f * (1.0f - elapsed / 800.0f);
                        }

                        break;
                    }
                }
                ImGui::PushID(static_cast<int>(address));

                if (changeAlpha > 0.0f) {
                    ImGui::TableSetBgColor(
                        ImGuiTableBgTarget_CellBg,
                        IM_COL32(45, 190, 155, static_cast<int>(changeAlpha))
                    );
                }

                if (isPC) {
                    ImGui::TableSetBgColor(
                        ImGuiTableBgTarget_CellBg,
                        IM_COL32(105, 65, 175, 150)
                    );
                }
                else if (isI) {
                    ImGui::TableSetBgColor(
                        ImGuiTableBgTarget_CellBg,
                        IM_COL32(165, 120, 45, 115)
                    );
                }
                else if (hasWriteBreakpoint) {
                    ImGui::TableSetBgColor(
                        ImGuiTableBgTarget_CellBg,
                        IM_COL32(145, 65, 65, 105)
                    );
                }

                if (isSelected) {
                    ImGui::PushStyleColor(
                        ImGuiCol_Header,
                        ImVec4(0.55f, 0.32f, 0.82f, 1.0f)
                    );
                }

                if (isPC) {
                    ImGui::PushStyleColor(
                        ImGuiCol_Text,
                        ImVec4(0.90f, 0.78f, 1.0f, 1.0f)
                    );
                }
                else if (isI) {
                    ImGui::PushStyleColor(
                        ImGuiCol_Text,
                        ImVec4(1.0f, 0.82f, 0.48f, 1.0f)
                    );
                }

                char byteText[16];

                std::snprintf(
                    byteText,
                    sizeof(byteText),
                    "%02X##memory_%03X",
                    value,
                    static_cast<unsigned>(address)
                );

                if (ImGui::Selectable(
                    byteText,
                    isSelected,
                    ImGuiSelectableFlags_None,
                    ImVec2(0.0f, 0.0f)
                )) {
                    selectedMemoryAddress = currentAddress;
                }

                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip(
                        "Address: %s\nValue: 0x%02X%s",
                        hexValue(currentAddress, 3).c_str(),
                        value,
                        hasWriteBreakpoint ? "\nWrite breakpoint active" : ""
                    );
                }

                if (isPC || isI) {
                    ImGui::PopStyleColor();
                }

                if (isSelected) {
                    if (jumpToSelection) {
                        ImGui::SetScrollHereY(0.5f);
                        jumpToSelection = false;
                    }

                    ImGui::PopStyleColor();
                }

                ImGui::PopID();
            }
        }

        ImGui::EndTable();
    }

    ImGui::PopStyleVar();

    ImGui::EndChild(); // MemoryGridPanel

    ImGui::SameLine(0, 10);

    //Selected Byte Inspector
    ImGui::BeginChild(
        "MemoryInspectorPanel",
        ImVec2(0, 0),
        true
    );

    if (selectedMemoryAddress < MEMORY_SIZE) {

        std::uint8_t value = cpu.memory[selectedMemoryAddress];

        char binaryText[9];

        for (int bit = 0; bit < 8; bit++) {
            binaryText[bit] =
                (value & (1 << (7 - bit))) ? '1' : '0';
        }

        binaryText[8] = '\0';

        char character = std::isprint(
            static_cast<unsigned char>(value)
        ) ? static_cast<char>(value) : '.';

        int bitsSet = 0;

        for (int bit = 0; bit < 8; bit++) {
            if (value & (1 << bit)) {
                bitsSet++;
            }
        }

        //Inspector heading.
        ImGui::TextColored(
            ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
            "SELECTED BYTE"
        );

        ImGui::SameLine(0, 10);

        ImGui::TextColored(
            ImVec4(0.90f, 0.85f, 1.0f, 1.0f),
            "%s",
            hexValue(selectedMemoryAddress, 3).c_str()
        );

        ImGui::Separator();

        //Memory write breakpoint

        bool selectedHasWriteBreakpoint =
            hasMemoryWriteBreakpoint(breakpoints, selectedMemoryAddress);

        if (selectedHasWriteBreakpoint) {
            ImGui::PushStyleColor(
                ImGuiCol_Button,
                ImVec4(0.48f, 0.20f, 0.22f, 1.0f)
            );

            ImGui::PushStyleColor(
                ImGuiCol_ButtonHovered,
                ImVec4(0.60f, 0.25f, 0.28f, 1.0f)
            );
        }
        else {
            ImGui::PushStyleColor(
                ImGuiCol_Button,
                ImVec4(0.20f, 0.16f, 0.27f, 1.0f)
            );

            ImGui::PushStyleColor(
                ImGuiCol_ButtonHovered,
                ImVec4(0.35f, 0.24f, 0.45f, 1.0f)
            );
        }

        if (ImGui::Button(
            selectedHasWriteBreakpoint
                ? "REMOVE WRITE BP"
                : "SET WRITE BP",
            ImVec2(-1.0f, 29.0f)
        )) {
            if (selectedHasWriteBreakpoint) {
                removeMemoryWriteBreakpoint(
                    breakpoints,
                    selectedMemoryAddress
                );
            }
            else {
                addMemoryWriteBreakpoint(
                    breakpoints,
                    selectedMemoryAddress
                );
            }
        }

        ImGui::PopStyleColor(2);

        if (selectedHasWriteBreakpoint) {
            ImGui::TextColored(
                ImVec4(1.0f, 0.55f, 0.55f, 1.0f),
                "WRITE BREAKPOINT ACTIVE"
            );
        }
        else {
            ImGui::TextDisabled("No write breakpoint");
        }

        ImGui::Separator();

        if (memoryWriteBreakpointHit) {
            ImGui::TextColored(
                ImVec4(1.0f, 0.45f, 0.40f, 1.0f),
                "WRITE BREAKPOINT HIT"
            );

            ImGui::Text(
                "Address: %s",
                hexValue(memoryWriteBreakpointAddress, 3).c_str()
            );

            ImGui::Separator();
        }
        //Main byte value.
        ImGui::TextDisabled("VALUE");

        ImGui::SameLine(75);

        ImGui::TextColored(
            ImVec4(0.80f, 0.62f, 1.0f, 1.0f),
            "%s",
            hexValue(value, 2).c_str()
        );

        ImGui::Separator();

        //Byte ppt
        ImGui::PushStyleVar(
            ImGuiStyleVar_CellPadding,
            ImVec2(8.0f, 5.0f)
        );

        if (ImGui::BeginTable(
            "SelectedByteInfo",
            2,
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerH |
            ImGuiTableFlags_SizingStretchProp
        )) {

            ImGui::TableSetupColumn(
                "PROPERTY",
                ImGuiTableColumnFlags_WidthFixed,
                105.0f
            );

            ImGui::TableSetupColumn(
                "VALUE",
                ImGuiTableColumnFlags_WidthStretch
            );

            //Dec
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextDisabled("DECIMAL");

            ImGui::TableNextColumn();
            ImGui::Text("%u", static_cast<unsigned>(value));

            //Bin
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextDisabled("BINARY");

            ImGui::TableNextColumn();
            ImGui::Text("%s", binaryText);

            //Character
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextDisabled("CHARACTER");

            ImGui::TableNextColumn();
            ImGui::Text("'%c'", character);

            //Bitset column
            ImGui::TableNextRow();

            ImGui::TableNextColumn();
            ImGui::TextDisabled("BITS SET");

            ImGui::TableNextColumn();
            ImGui::Text("%d / 8", bitsSet);

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
    }

    ImGui::EndChild(); //MemoryInspectorPanel

    ImGui::EndTabItem();
}

        