#include "ui.hpp"
#include "ui/watch_tab.hpp"
#include "ui/disassembly_tab.hpp"
#include "ui/panels.hpp"
#include "ui/memory_tab.hpp"
#include "ui/registers_tab.hpp"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace {
    void updateHistoryHighlights(const History& history, UIState& uiState, Uint32 now) {
        if (!uiState.historyCursorInitialized) {
            uiState.previousHistoryCursor = history.cursor;
            uiState.historyCursorInitialized = true;
        }
        else if (history.cursor != uiState.previousHistoryCursor) {
            const StepRecord* changedRecord = nullptr;

            //step forward
            if (history.cursor > uiState.previousHistoryCursor &&
                history.cursor > 0 &&
                history.cursor <= history.records.size()) {
                changedRecord = &history.records[history.cursor - 1];
            }
            // Step back
            else if (history.cursor < uiState.previousHistoryCursor &&
                    history.cursor < history.records.size()) {
                changedRecord = &history.records[history.cursor];
            }

            if (changedRecord) {
                for (const auto& change : changedRecord->changes) {
                    bool alreadyHighlighted = false;

                    for (auto& highlight : uiState.memoryHighlights) {
                        if (highlight.address == change.index) {
                            highlight.startTime = now;
                            alreadyHighlighted = true;
                            break;
                        }
                    }

                    if (!alreadyHighlighted) {
                        uiState.memoryHighlights.push_back({
                            change.index,
                            now
                        });
                    }
                }
            }

            uiState.previousHistoryCursor = history.cursor;
        }

        uiState.memoryHighlights.erase(
            std::remove_if(
                uiState.memoryHighlights.begin(),
                uiState.memoryHighlights.end(),
                [now](const MemoryHighlight& highlight) {
                    return now - highlight.startTime >= 800;
                }
            ),
            uiState.memoryHighlights.end()
        );
    }

    void updateRegisterTracking(const CPU& cpu, RegisterTrackingState& registerState, Uint32 now) {
        std::array<std::uint16_t, 21> currentRegisters{};

        for (int i = 0; i < 16; i++) {
            currentRegisters[i] = cpu.V[i];
        }

        currentRegisters[16] = cpu.I;
        currentRegisters[17] = cpu.pc;
        currentRegisters[18] = cpu.sp;
        currentRegisters[19] = cpu.delayTimer;
        currentRegisters[20] = cpu.soundTimer;

        if (registerState.initialized) {
            for (int i = 0; i < 21; i++) {
                if (currentRegisters[i] != registerState.previousValues[i]) registerState.changedAt[i] = now;
            }
        }
        else {
            registerState.initialized = true;
        }

        registerState.previousValues = currentRegisters;
    }

    void drawExeControls(const History& history, EventControls& controls) {
        ImGui::SetNextWindowPos(ImVec2(12, 710));
        ImGui::SetNextWindowSize(ImVec2(1256, 72));

        ImGui::Begin(
            "Execution Controls",
            nullptr,
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse
        );

        if (ImGui::Button(controls.isPaused ? "Continue" : "Pause")) {
            controls.isPaused = !controls.isPaused;
        }

        ImGui::SameLine();

        if (ImGui::Button("Step Back")) {
            controls.isPaused = true;
            controls.stepBackRequested = true;
        }

        ImGui::SameLine();

        if (ImGui::Button("Step Forward")) {
            controls.isPaused = true;
            controls.stepForwardRequested = true;
        }

        ImGui::SameLine();

        if (ImGui::Button("Reset")) {
            controls.resetRequested = true;
        }

        //exec history
        ImGui::SameLine(430);

        std::size_t rewindDepth = history.cursor;
        std::size_t forwardDepth = history.records.size() - history.cursor;

        ImGui::Text(
            "HIST %zu/%zu  [B:%zu F:%zu]",
            history.cursor,
            HISTORY_LIMIT,
            rewindDepth,
            forwardDepth
        );

        if (history.records.size() >= HISTORY_LIMIT) {
            ImGui::SameLine();
            ImGui::TextColored(
                ImVec4(1.0f, 0.65f, 0.25f, 1.0f),
                "FULL"
            );
        }

        // Execution speed
        ImGui::SameLine(850);
        ImGui::TextDisabled("SPEED");
        ImGui::SameLine();

        if (ImGui::Button("-")) {
            if (controls.instructionsPerSecond > 60) {
                controls.instructionsPerSecond -= 60;
            }
        }

        ImGui::SameLine();
        ImGui::Text("%d IPS", controls.instructionsPerSecond);
        ImGui::SameLine();

        if (ImGui::Button("+")) {
            if (controls.instructionsPerSecond < 6000) {
                controls.instructionsPerSecond += 60;
            }
        }

        ImGui::End();
    }

}

bool initImGui(SDL_Window* window, SDL_Renderer* renderer) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 5.0f;
    style.ScrollbarSize = 8.0f;
    style.ScrollbarRounding = 6.0f;
    style.WindowPadding = ImVec2(12.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);

    style.Colors[ImGuiCol_WindowBg]      = ImVec4(0.075f, 0.065f, 0.105f, 1.0f);
    style.Colors[ImGuiCol_TitleBg]       = ImVec4(0.12f, 0.09f, 0.18f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.20f, 0.12f, 0.32f, 1.0f);
    style.Colors[ImGuiCol_FrameBg]       = ImVec4(0.14f, 0.12f, 0.19f, 1.0f);
    style.Colors[ImGuiCol_Button]        = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive]  = ImVec4(0.50f, 0.30f, 0.75f, 1.0f);
    style.Colors[ImGuiCol_Header]        = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_CheckMark]     = ImVec4(0.70f, 0.50f, 1.0f, 1.0f);

    if (!ImGui_ImplSDL2_InitForSDLRenderer(window, renderer)) {
        ImGui::DestroyContext();
        return false;
    }

    if (!ImGui_ImplSDLRenderer2_Init(renderer)) {
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    return true;
}

void shutdownImGui() {
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void beginImGuiFrame(const CPU& cpu, Breakpoints& breakpoints, const History& history,
                     std::uint16_t& selectedMemoryAddress, EventControls& controls,
                     bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress,
                     UIState& uiState) {
    if (!uiState.previousPCInitialized) {
        uiState.previousPC = cpu.pc;
        uiState.previousPCInitialized = true;
    }
    else {
        if (controls.isPaused && cpu.pc != uiState.previousPC) {
            uiState.disassembly.scrollToCurrentPC = true;
        }
        uiState.previousPC = cpu.pc;
    }

    if (!uiState.inspection.initialized || uiState.inspection.followsPC) {
        uiState.inspection.inspectedPC = cpu.pc;
        uiState.inspection.initialized = true;
    }

    Uint32 now = SDL_GetTicks();

    updateHistoryHighlights(history, uiState, now);
    updateWatchValues(cpu, uiState.watch, now);
    updateRegisterTracking(cpu, uiState.registers, now);

    if (uiState.inspection.inspectedPC < MEMORY_SIZE - 1) {
        uiState.inspection.inspectedOpcode = static_cast<std::uint16_t>(
            (cpu.memory[uiState.inspection.inspectedPC] << 8) |
            cpu.memory[uiState.inspection.inspectedPC + 1]);
    }
    else {
        uiState.inspection.inspectedOpcode = 0;
    }

    uiState.inspection.initialized = true;

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    //Panels
    drawHeaderPanel(cpu, controls.isPaused);
    drawDisplayPanel(cpu);
    drawCIPanel(cpu, uiState.inspection);
    drawRegPanel(cpu, uiState.registers, now);
    drawStackPanel(cpu);

    //Bottom Workspace
    ImGui::SetNextWindowPos(ImVec2(12, 480));
    ImGui::SetNextWindowSize(ImVec2(1256, 222));

    ImGui::Begin("Workspace", nullptr, panelFlags);

    if (ImGui::BeginTabBar("DebuggerTabs", ImGuiTabBarFlags_None)) {
        drawWatchTab(uiState.watch, now);

        bool selectDisassembly = uiState.firstTabSelection;
        uiState.firstTabSelection = false;

        drawDisassemblyTab(cpu, breakpoints, uiState.disassembly, uiState.inspection, selectDisassembly);
        drawRegistersTab(cpu, uiState.registers, now);
        drawMemoryTab(cpu, breakpoints, selectedMemoryAddress, uiState.memoryHighlights,
                        memoryWriteBreakpointHit, memoryWriteBreakpointAddress, uiState.memoryView);

        ImGui::EndTabBar();
    }

    ImGui::End();

    //execution control bar
    drawExeControls(history, controls);
}

void finishImGuiFrame(SDL_Renderer* renderer) {
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(
        ImGui::GetDrawData(),
        renderer
    );

    SDL_RenderPresent(renderer);
}

void render(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    SDL_RenderClear(renderer);

    finishImGuiFrame(renderer);
}
