#include "watch_tab.hpp"
#include "ui_common.hpp"

#include "imgui.h"
#include <cstdint>
#include <vector>

namespace{

    enum class WatchType {
        Register,
        Memory
    };

    struct WatchEntry {
        std::string label;
        WatchType type;
        std::uint16_t index;
        std::uint16_t value = 0;
        std::uint16_t previousValue = 0;
        Uint32 changedAt = 0;
        bool initialized = false;
    };

    static std::vector<WatchEntry> watches;
    static char watchInput[16] = "";
    static std::string watchMessage;

    std::uint16_t readWatchValue(const WatchEntry& watch, const CPU& cpu){
        if (watch.type == WatchType::Memory) return cpu.memory[watch.index];

        if (watch.index <= 15) return cpu.V[watch.index];

        switch (watch.index) {
            case 16: return cpu.I;
            case 17: return cpu.pc;
            case 18: return cpu.sp;
            case 19: return cpu.delayTimer;
            case 20: return cpu.soundTimer;
            default: return 0;
        }
    }

    bool addWatch(){
        std::string input = watchInput;

        for (char& c : input) {
            c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(c))
            );
        }

        WatchEntry watch{};

        if (input == "I") {
            watch.label = "I";
            watch.type = WatchType::Register;
            watch.index = 16;
        }
        else if (input == "PC") {
            watch.label = "PC";
            watch.type = WatchType::Register;
            watch.index = 17;
        }
        else if (input == "SP") {
            watch.label = "SP";
            watch.type = WatchType::Register;
            watch.index = 18;
        }
        else if (input == "DT"){
            watch.label = "DT";
            watch.type = WatchType::Register;
            watch.index = 19;
        }
        else if (input == "ST"){
            watch.label = "ST";
            watch.type = WatchType::Register;
            watch.index = 20;
        }
        else if (input.size() == 2 && input[0] == 'V' &&std::isxdigit(static_cast<unsigned char>(input[1]))){
            int regIndex = std::isdigit(static_cast<unsigned char>(input[1]))
                                ? input[1] - '0' : input[1] - 'A' + 10;

            watch.label = input;
            watch.type = WatchType::Register;
            watch.index = static_cast<std::uint16_t>(regIndex);
        }
        else if (input.size() > 2 &&input[0] == '0' && input[1] == 'X') {
            char* end = nullptr;

            unsigned long address = std::strtoul(input.c_str() + 2, &end, 16);
            if (end == input.c_str() + 2 ||*end != '\0' ||address >= MEMORY_SIZE){
                watchMessage = "Invalid memory address.";
                return false;
            }

            watch.label = "MEM[" + hexValue(address, 3) + "]";
            watch.type = WatchType::Memory;
            watch.index = static_cast<std::uint16_t>(address);
        }
        else {
            watchMessage = "Invalid expression. Use V0-VF, I, PC, SP, DT, ST or 0x000-0xFFF.";
            return false;
        }

        //for duplis 
        for (const auto& w : watches) {
            if (w.label == watch.label){
                watchMessage = "This expression is already being watched.";
                return false;
            }
        }

        watches.push_back(watch);
        watchInput[0] = '\0';
        watchMessage.clear();

        return true;
    };
}

void updateWatchValues(const CPU& cpu, Uint32 now) {
    for (auto& w : watches) {
        std::uint16_t currentValue = readWatchValue(w, cpu);

        if (!w.initialized) {
            w.value = currentValue;
            w.previousValue = currentValue;
            w.initialized = true;
        }
        else if (currentValue != w.value){
            w.previousValue = w.value;
            w.value = currentValue;
            w.changedAt = now;
        }
    }
}

void drawWatchTab(Uint32 now){
    if (!ImGui::BeginTabItem("Watch")) return;

    //header
    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "WATCH EXPRESSIONS"
    );

    ImGui::SameLine();

    ImGui::TextDisabled(
        "| %zu WATCHED",
        watches.size()
    );

    ImGui::Separator();

    //tool bar
    ImGui::TextDisabled("EXPRESSION");

    ImGui::SetNextItemWidth(210.0f);

    if (ImGui::InputTextWithHint(
        "##WatchInput",
        "e.g. V0, PC, I, 0x300",
        watchInput,
        sizeof(watchInput)
    )) {
        watchMessage.clear();
    }

    ImGui::SameLine();

    if (ImGui::Button(" + Add Watch ")) {
        addWatch();
    }

    if (!watchMessage.empty()) {
        ImGui::TextColored(
            ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
            "%s",
            watchMessage.c_str()
        );
    }

    ImGui::Separator();

    //table
    if (ImGui::BeginTable(
        "WatchTable",
        4,
        ImGuiTableFlags_BordersInnerV |
        ImGuiTableFlags_BordersOuter |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_SizingStretchProp
    )) {
        ImGui::TableSetupColumn(
            "EXPRESSION",
            ImGuiTableColumnFlags_WidthStretch,
            1.5f
        );

        ImGui::TableSetupColumn(
            "CURRENT",
            ImGuiTableColumnFlags_WidthStretch,
            0.8f
        );

        ImGui::TableSetupColumn(
            "PREVIOUS",
            ImGuiTableColumnFlags_WidthStretch,
            0.8f
        );

        ImGui::TableSetupColumn(
            "ACTION",
            ImGuiTableColumnFlags_WidthFixed,
            65.0f
        );

        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();

        int removeIndex = -1;

        for (int i = 0; i < static_cast<int>(watches.size()); i++) {

            const WatchEntry& watch = watches[i];

            const int width =
                (watch.type == WatchType::Memory ||
                watch.index <= 15 ||
                watch.index == 19 ||
                watch.index == 20) ? 2 : 3;

            const bool recentlyChanged = watch.changedAt != 0 && now - watch.changedAt < 800;

            ImGui::TableNextRow();

            // Expression
            ImGui::TableNextColumn();

            ImGui::TextUnformatted(watch.label.c_str());

            // Current value
            ImGui::TableNextColumn();

            if (recentlyChanged) {
                ImGui::TextColored(
                    ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
                    "%s",
                    hexValue(watch.value, width).c_str()
                );
            }
            else {
                ImGui::Text(
                    "%s",
                    hexValue(watch.value, width).c_str()
                );
            }

            // Previous value
            ImGui::TableNextColumn();

            ImGui::TextDisabled(
                "%s",
                hexValue(watch.previousValue, width).c_str()
            );

            // Remove
            ImGui::TableNextColumn();

            ImGui::PushID(i);

            if (ImGui::SmallButton("Remove")) {
                removeIndex = i;
            }

            ImGui::PopID();
        }

        ImGui::EndTable();

        if (removeIndex >= 0) {
            watches.erase(watches.begin() + removeIndex);
        }
    }

    //empty state
    if (watches.empty()) {
        ImGui::Spacing();

        ImGui::TextDisabled(
            "No expressions being watched."
        );

        ImGui::TextDisabled(
            "Add a register or memory address to monitor its value."
        );
    }

    ImGui::EndTabItem();
}
