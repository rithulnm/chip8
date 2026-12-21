#include "ui.hpp"
#include "ui/watch_tab.hpp"
#include "ui/ui_common.hpp"
#include "ui/disassembly_tab.hpp"
#include "ui/panels.hpp"
#include "ui/memory_tab.hpp"
#include "ui/registers_tab.hpp"
#include "input.hpp"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

#include <vector>
#include <iostream>
#include <cmath>
#include <cstdint>
#include "disassembler.hpp"
#include <cstdio>
#include <cctype>
#include <algorithm>
#include <string>

bool initImGui(SDL_Window* window, SDL_Renderer* renderer){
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

    style.Colors[ImGuiCol_WindowBg]        = ImVec4(0.075f, 0.065f, 0.105f, 1.0f);
    style.Colors[ImGuiCol_TitleBg]         = ImVec4(0.12f, 0.09f, 0.18f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive]   = ImVec4(0.20f, 0.12f, 0.32f, 1.0f);
    style.Colors[ImGuiCol_FrameBg]         = ImVec4(0.14f, 0.12f, 0.19f, 1.0f);
    style.Colors[ImGuiCol_Button]          = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered]   = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive]    = ImVec4(0.50f, 0.30f, 0.75f, 1.0f);
    style.Colors[ImGuiCol_Header]          = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered]   = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_CheckMark]       = ImVec4(0.70f, 0.50f, 1.0f, 1.0f);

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
    bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress) {


    static DisassemblyState disassemblyState;
    static InspectionState inspection;

    static bool previousPCInitialized = false;
    static std::uint16_t previousPC = 0;

    static std::vector<MemoryHighlight> memoryHighlights;

    static std::size_t previousHistoryCursor = history.cursor;
    static bool historyCursorInitialized = false;

    static bool firstTabSelection = true;

    static std::string conditionMessage;


    if (!previousPCInitialized) {
        previousPC = cpu.pc;
        previousPCInitialized = true;
    }
    else {
        if (controls.isPaused && cpu.pc != previousPC) {
            disassemblyState.scrollToCurrentPC = true;
        }

        previousPC = cpu.pc;
    }

    if (!inspection.initialized || inspection.followsPC) {
        inspection.inspectedPC = cpu.pc;
        inspection.initialized = true;
    }

    if (!historyCursorInitialized) {
        previousHistoryCursor = history.cursor;
        historyCursorInitialized = true;
    }
    else if (history.cursor != previousHistoryCursor) {

        const StepRecord* changedRecord = nullptr;

        //SF
        if (history.cursor > previousHistoryCursor &&
            history.cursor > 0 &&
            history.cursor <= history.records.size()) {

            changedRecord = &history.records[history.cursor - 1];
        }

        //SB
        else if (history.cursor < previousHistoryCursor &&
                history.cursor < history.records.size()) {

            changedRecord = &history.records[history.cursor];
        }

        if (changedRecord) {
            Uint32 now = SDL_GetTicks();

            for (const auto& change : changedRecord->changes) {

                bool alreadyHighlighted = false;

                for (auto& highlight : memoryHighlights) {
                    if (highlight.address == change.index) {
                        highlight.startTime = now;
                        alreadyHighlighted = true;
                        break;
                    }
                }

                if (!alreadyHighlighted) {
                    memoryHighlights.push_back({
                        change.index,
                        now
                    });
                }
            }
        }

        previousHistoryCursor = history.cursor;
    }


    Uint32 now = SDL_GetTicks();

    updateWatchValues(cpu, now);

    memoryHighlights.erase(
        std::remove_if(
            memoryHighlights.begin(),
            memoryHighlights.end(),
            [now](const MemoryHighlight& highlight) {
                return now - highlight.startTime >= 800;
            }
        ),
        memoryHighlights.end()
    );


    //register change tracking
    static RegisterTrackingState registerState;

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
            if (currentRegisters[i] != registerState.previousValues[i]) {
                registerState.changedAt[i] = now;
            }
        }
    }
    else {
        registerState.initialized = true;
    }

    registerState.previousValues = currentRegisters;

    if (inspection.inspectedPC < MEMORY_SIZE - 1) {
        inspection.inspectedOpcode = static_cast<std::uint16_t>(
            (cpu.memory[inspection.inspectedPC] << 8) | cpu.memory[inspection.inspectedPC + 1]);
    }
    else {
        inspection.inspectedOpcode = 0;
    }

    inspection.initialized = true;

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    //HEADER
    drawHeaderPanel(cpu, controls.isPaused);


    //CHIP-8 DISPLAY PANEL
    drawDisplayPanel(cpu);

    //CURRENT INSTRUCTION
    drawCIPanel(cpu, inspection);

    //REGISTERS
    drawRegPanel(cpu, registerState, now);

    //TIMERS AND STACK
    drawStackPanel(cpu);


    //Bottom WorkSpace
    ImGui::SetNextWindowPos(ImVec2(12, 480));
    ImGui::SetNextWindowSize(ImVec2(1256, 222));

    ImGui::Begin("Workspace", nullptr, panelFlags);

    if (ImGui::BeginTabBar("DebuggerTabs", ImGuiTabBarFlags_None)){

        drawWatchTab(now);

        bool selectDisassembly = firstTabSelection;
        firstTabSelection = false;

        drawDisassemblyTab(cpu, breakpoints, disassemblyState, inspection, selectDisassembly);

        drawRegistersTab(cpu, registerState, now);

        //memoy tab
        drawMemoryTab(cpu, breakpoints, selectedMemoryAddress, memoryHighlights, memoryWriteBreakpointHit, memoryWriteBreakpointAddress);

        ImGui::EndTabBar();
    }

    ImGui::End();


    //Exe control bar
    ImGui::SetNextWindowPos(ImVec2(12, 710));
    ImGui::SetNextWindowSize(ImVec2(1256, 72));

    ImGui::Begin(
        "Execution Controls",
        nullptr,
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse
    );

    // Execution buttons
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

    // Execution history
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

void finishImGuiFrame(SDL_Renderer* renderer){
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
