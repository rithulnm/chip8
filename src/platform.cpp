#include "platform.hpp"
#include "input.hpp"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

#include <vector>
#include <iostream>
#include <cmath>
#include <cstdint>
#include "disassembler.hpp"
#include <iomanip>
#include <sstream>
#include <cstdio>
#include <cctype>
#include <algorithm>
#include <string>
#include <cstdlib>

int getKey(SDL_Keycode key) {
    switch (key) {
        case SDLK_1: return 0x1;
        case SDLK_2: return 0x2;
        case SDLK_3: return 0x3;
        case SDLK_4: return 0xC;

        case SDLK_q: return 0x4;
        case SDLK_w: return 0x5;
        case SDLK_e: return 0x6;
        case SDLK_r: return 0xD;

        case SDLK_a: return 0x7;
        case SDLK_s: return 0x8;
        case SDLK_d: return 0x9;
        case SDLK_f: return 0xE;

        case SDLK_z: return 0xA;
        case SDLK_x: return 0x0;
        case SDLK_c: return 0xB;
        case SDLK_v: return 0xF;

        default: return -1;
    }
}

struct AudioData {
    bool playing = false;
    double phase = 0.0;
};

static AudioData audioData;
static SDL_AudioDeviceID audioDevice = 0;

void audioCallback(void* userdata, Uint8* stream, int length) {
    AudioData* data = static_cast<AudioData*>(userdata);

    Sint16* buffer = reinterpret_cast<Sint16*>(stream);
    int samples = length / sizeof(Sint16);

    const double frequency = 440.0;
    const double sampleRate = 44100.0;
    const double phaseIncrement = frequency / sampleRate;

    for (int i = 0; i < samples; i++) {
        if (data->playing) {
            buffer[i] = (data->phase < 0.5) ? 5000 : -5000;
            data->phase += phaseIncrement;

            if (data->phase >= 1.0)
                data->phase -= 1.0;
        }
        else {
            buffer[i] = 0;
        }
    }
}

bool initAudio() {
    SDL_AudioSpec want{};

    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = audioCallback;
    want.userdata = &audioData;

    audioDevice = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);

    if (audioDevice == 0){
        std::cout << "Audio Device Error: "
                  << SDL_GetError() << '\n';
        return false;
    }

    SDL_PauseAudioDevice(audioDevice, 0);

    return true;
}

void setSound(bool playing) {
    if (audioDevice == 0) return;

    SDL_LockAudioDevice(audioDevice);
    audioData.playing = playing;
    SDL_UnlockAudioDevice(audioDevice);
}

void shutdownAudio() {
    if (audioDevice != 0){
        SDL_CloseAudioDevice(audioDevice);
        audioDevice = 0;
    }
}

bool init(SDL_Window*& window,SDL_Renderer*& renderer){
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)<0){
        std::cout << "Video/Audio Init Error\n" << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }
    window = SDL_CreateWindow("PELIT",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED, 1280, 800, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (window == nullptr){
        std::cout << "Window Creation Error\n" << SDL_GetError() << std::endl;
        renderer = nullptr;
        SDL_Quit();
        return false;
    }
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer == nullptr){
        std::cout << "Renderer Creation Error\n" << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        window = nullptr;
        SDL_Quit();
        return false;
    }
    
    return true;
}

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

static std::string formatHex(std::uint32_t value, int width)
{
    std::ostringstream out;
    out << "0x"
        << std::uppercase
        << std::hex
        << std::setfill('0')
        << std::setw(width)
        << value;
    return out.str();
}

constexpr float DISPLAY_SCALE = 11.0f;

void beginImGuiFrame(const CPU& cpu, Breakpoints& breakpoints, const History& history, 
    std::uint16_t& selectedAddress, std::uint16_t& selectedMemoryAddress, bool& isPaused, 
    bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested, int& instructionsPerSecond,
    bool memoryWriteBreakpointHit, std::uint16_t memoryWriteBreakpointAddress) {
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

    static bool inspectionInitialized = false;
    static bool inspectionFollowsPC = false;
    static std::uint16_t inspectedPC = 0;
    static std::uint16_t inspectedOpcode = 0;

    static bool previousPCInitialized = false;
    static std::uint16_t previousPC = 0;

    static bool scrollToSelectedAddress = false;

    struct MemoryHighlight {
        std::uint16_t address;
        Uint32 startTime;
    };

    static std::vector<MemoryHighlight> memoryHighlights;
    static std::size_t previousHistoryCursor = history.cursor;
    static bool historyCursorInitialized = false;

    static bool firstTabSelection = true;

    static std::uint16_t editingBreakpointAddress = 0;
    static int conditionRegisterIndex = 0;
    static int conditionOperator = 0;
    static char conditionValue[8] = "00";
    static std::string conditionMessage;

    
    auto readWatchValue = [&](const WatchEntry& watch) -> std::uint16_t {
        if (watch.type == WatchType::Memory) {
            return cpu.memory[watch.index];
        }

        switch (watch.index) {
            case 0: return cpu.V[0];
            case 1: return cpu.V[1];
            case 2: return cpu.V[2];
            case 3: return cpu.V[3];
            case 4: return cpu.V[4];
            case 5: return cpu.V[5];
            case 6: return cpu.V[6];
            case 7: return cpu.V[7];
            case 8: return cpu.V[8];
            case 9: return cpu.V[9];
            case 10: return cpu.V[10];
            case 11: return cpu.V[11];
            case 12: return cpu.V[12];
            case 13: return cpu.V[13];
            case 14: return cpu.V[14];
            case 15: return cpu.V[15];

            case 16: return cpu.I;
            case 17: return cpu.pc;
            case 18: return cpu.sp;
            case 19: return cpu.delayTimer;
            case 20: return cpu.soundTimer;

            default: return 0;
        }
    };

    auto addWatch = [&]() {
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
        else if (input == "DT") {
            watch.label = "DT";
            watch.type = WatchType::Register;
            watch.index = 19;
        }
        else if (input == "ST") {
            watch.label = "ST";
            watch.type = WatchType::Register;
            watch.index = 20;
        }
        else if (input.size() == 2 &&
                input[0] == 'V' &&
                std::isxdigit(static_cast<unsigned char>(input[1]))) {

            int registerIndex = std::isdigit(
                static_cast<unsigned char>(input[1])
            )
                ? input[1] - '0'
                : input[1] - 'A' + 10;

            watch.label = input;
            watch.type = WatchType::Register;
            watch.index = static_cast<std::uint16_t>(registerIndex);
        }
        else if (input.size() > 2 &&
                input[0] == '0' &&
                input[1] == 'X') {

            char* end = nullptr;

            unsigned long address = std::strtoul(
                input.c_str() + 2,
                &end,
                16
            );

            if (end == input.c_str() + 2 ||
                *end != '\0' ||
                address >= MEMORY_SIZE) {
                watchMessage = "Invalid memory address.";
                return false;
            }

            watch.label = "MEM[" + formatHex(address, 3) + "]";
            watch.type = WatchType::Memory;
            watch.index = static_cast<std::uint16_t>(address);
        }
        else {
            watchMessage =
                "Invalid expression. Use V0-VF, I, PC, SP, DT, ST or 0x000-0xFFF.";
            return false;
        }

        //for duplis 
        for (const auto& exist : watches) {
            if (exist.label == watch.label) {
                watchMessage = "This expression is already being watched.";
                return false;
            }
        }

        watches.push_back(watch);
        watchInput[0] = '\0';
        watchMessage.clear();

        return true;
    };


    bool scrollToCurrentPC = false;

    if (!previousPCInitialized) {
        previousPC = cpu.pc;
        previousPCInitialized = true;
    }
    else {
        if (isPaused && cpu.pc != previousPC) {
            scrollToCurrentPC = true;
        }

        previousPC = cpu.pc;
    }

    if (!inspectionInitialized || inspectionFollowsPC) {
        inspectedPC = cpu.pc;
        inspectionInitialized = true;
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

    for (auto& watch : watches) {
        std::uint16_t currentValue = readWatchValue(watch);

        if (!watch.initialized) {
            watch.value = currentValue;
            watch.previousValue = currentValue;
            watch.initialized = true;
        }
        else if (currentValue != watch.value) {
            watch.previousValue = watch.value;
            watch.value = currentValue;
            watch.changedAt = now;
        }
    }

    //register change tracking
    static std::array<std::uint16_t, 21> previousRegisters{};
    static std::array<Uint32, 21> registerChangedAt{};
    static bool registersInitialized = false;

    std::array<std::uint16_t, 21> currentRegisters{};

    for (int i = 0; i < 16; i++) {
        currentRegisters[i] = cpu.V[i];
    }

    currentRegisters[16] = cpu.I;
    currentRegisters[17] = cpu.pc;
    currentRegisters[18] = cpu.sp;
    currentRegisters[19] = cpu.delayTimer;
    currentRegisters[20] = cpu.soundTimer;

    if (registersInitialized) {
        for (int i = 0; i < 21; i++) {
            if (currentRegisters[i] != previousRegisters[i]) {
                registerChangedAt[i] = now;
            }
        }
    }
    else {
        registersInitialized = true;
    }

    previousRegisters = currentRegisters;

    if (inspectedPC < MEMORY_SIZE - 1) {
        inspectedOpcode = static_cast<std::uint16_t>(
            (cpu.memory[inspectedPC] << 8) |
            cpu.memory[inspectedPC + 1]
        );
    }
    else {
        inspectedOpcode = 0;
    }

    inspectionInitialized = true;

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    constexpr ImGuiWindowFlags panelFlags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings;

    //HEADER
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


    //CHIP-8 DISPLAY PANEL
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


    //CURRENT INSTRUCTION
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
        inspectionFollowsPC ? "Unfollow PC" : "Follow PC"
    )) {
        inspectionFollowsPC = !inspectionFollowsPC;

        if (inspectionFollowsPC) {
            inspectedPC = cpu.pc;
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
            formatHex(cpu.pc, 3).c_str()
        );

        // INSPECTED PC
        ImGui::TableNextColumn();
        ImGui::TextDisabled("INSPECTED PC");
        ImGui::TextColored(
            ImVec4(0.75f, 0.65f, 1.0f, 1.0f),
            "%s",
            formatHex(inspectedPC, 3).c_str()
        );

        // OPCODE
        ImGui::TableNextColumn();
        ImGui::TextDisabled("OPCODE");
        if (inspectedPC < MEMORY_SIZE - 1) {
            ImGui::TextColored(
                ImVec4(0.40f, 0.70f, 1.0f, 1.0f),
                "%s",
                formatHex(inspectedOpcode, 4).c_str()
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

    if (inspectedPC < MEMORY_SIZE - 1) {
        std::string instruction =
            disassemble(inspectedOpcode, cpu.quirks);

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

    auto drawSPval = [&](int index, std::uint16_t value) {
        if (registerChangedAt[index] != 0 &&
            now - registerChangedAt[index] < 800) {

            ImGui::TextColored(
                ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
                "%04X",
                value
            );
        }
        else {
            ImGui::Text("%04X", value);
        }
    };

    auto drawRegisterValue = [&](int index) {
        if (registerChangedAt[index] != 0 &&
            now - registerChangedAt[index] < 800) {

            ImGui::TextColored(
                ImVec4(0.40f, 0.90f, 0.70f, 1.0f),
                "%02X",
                cpu.V[index]
            );
        }
        else {
            ImGui::Text("%02X", cpu.V[index]);
        }
    };

    //REGISTERS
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
        drawRegisterValue(i);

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
    drawSPval(16, cpu.I);

    ImGui::SameLine(145);

    ImGui::TextDisabled("PC");
    ImGui::SameLine(175);
    drawSPval(17, cpu.pc);

    ImGui::SameLine(285);

    ImGui::TextDisabled("SP");
    ImGui::SameLine(315);
    drawSPval(18, cpu.sp);

    ImGui::TextDisabled("DT");
    ImGui::SameLine(35);
    drawSPval(19, cpu.delayTimer);

    ImGui::SameLine(145);

    ImGui::TextDisabled("ST");
    ImGui::SameLine(175);
    drawSPval(20, cpu.soundTimer);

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
                    formatHex(cpu.stack[i], 3).c_str()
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


    //TIMERS AND STACK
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
                formatHex(cpu.stack[cpu.sp - 1], 3).c_str()
            );
        }
        else {
            ImGui::TextDisabled("Empty");
        }

        ImGui::EndTable();
    }

    ImGui::End();


    //Bottom WorkSpace
    ImGui::SetNextWindowPos(ImVec2(12, 480));
    ImGui::SetNextWindowSize(ImVec2(1256, 222));

    ImGui::Begin("Workspace", nullptr, panelFlags);

    if (ImGui::BeginTabBar("DebuggerTabs", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem("Watch")) {

            // Header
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

            // Add watch toolbar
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

            // Watch table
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

                    const bool recentlyChanged =
                        watch.changedAt != 0 &&
                        now - watch.changedAt < 800;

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
                            formatHex(watch.value, width).c_str()
                        );
                    }
                    else {
                        ImGui::Text(
                            "%s",
                            formatHex(watch.value, width).c_str()
                        );
                    }

                    // Previous value
                    ImGui::TableNextColumn();

                    ImGui::TextDisabled(
                        "%s",
                        formatHex(watch.previousValue, width).c_str()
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

            // Empty state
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


        bool selectDisassembly = firstTabSelection;
        firstTabSelection = false;

        if (ImGui::BeginTabItem("Disassembly", nullptr, selectDisassembly ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None)){

            ImGui::BeginChild("DisassemblyList", ImVec2(0, 0), false);

            const ImU32 currentPCColor =
                IM_COL32(90, 55, 145, 100);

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

                    selectedAddress = destination;

                    inspectionFollowsPC = false;
                    inspectedPC = destination;

                    inspectedOpcode = static_cast<std::uint16_t>(
                        (cpu.memory[destination] << 8) |
                        cpu.memory[destination + 1]
                    );

                    scrollToSelectedAddress =
                        destination >= romStart &&
                        static_cast<std::uint32_t>(destination) + 1 < romEnd;
                };

                for (std::uint32_t address = romStart;
                    address + 1 < romEnd;
                    address += 2) {

                    std::uint16_t opcode =
                        (static_cast<std::uint16_t>(cpu.memory[address]) << 8) |
                        cpu.memory[address + 1];

                    std::string instruction =
                        disassemble(opcode, cpu.quirks);

                    const auto currentAddress =
                        static_cast<std::uint16_t>(address);

                    const bool isCurrentPC = currentAddress == cpu.pc;
                    const bool isSelected = currentAddress == selectedAddress;
                    const bool hasBP = hasBreakpoint(breakpoints, currentAddress);

                    ControlFlowInfo flow = getControlFlow(opcode, currentAddress, cpu.quirks);

                    ImGui::TableNextRow();

                    if (isCurrentPC) {
                        ImGui::TableSetBgColor(
                            ImGuiTableBgTarget_RowBg0,
                            currentPCColor
                        );
                    }

                    
                // BREAKPOINT GUTTER
                ImGui::TableSetColumnIndex(0);
                ImGui::PushID(static_cast<int>(address));

                const BPCondition* existingCondition = nullptr;

                for (const auto& condition : breakpoints.conditions) {
                    if (condition.address == currentAddress) {
                        existingCondition = &condition;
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
                            formatHex(currentAddress, 3).c_str()
                        );
                    }
                    else {
                        ImGui::SetTooltip(
                            "Unconditional breakpoint at %s\nRight-click to configure condition",
                            formatHex(currentAddress, 3).c_str()
                        );
                    }
                }

                // Left-click: add or remove breakpoint.
                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    if (hasBP) {
                        removeBreakpoint(breakpoints, currentAddress);
                    }
                    else {
                        addBreakpoint(breakpoints, currentAddress);
                    }
                }

                // Right-click: open condition editor.
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {

                    if (!hasBP) {
                        addBreakpoint(breakpoints, currentAddress);
                    }

                    editingBreakpointAddress = currentAddress;
                    conditionMessage.clear();

                    conditionRegisterIndex = 0;
                    conditionOperator = 0;
                    std::snprintf(conditionValue, sizeof(conditionValue), "00");

                    for (const auto& condition : breakpoints.conditions) {
                        if (condition.address == currentAddress) {
                            conditionRegisterIndex = condition.registerIndex;
                            conditionOperator = static_cast<int>(condition.operation);

                            std::snprintf(
                                conditionValue,
                                sizeof(conditionValue),
                                "%X",
                                condition.value
                            );

                            break;
                        }
                    }

                    ImGui::OpenPopup("BreakpointCondition");
                }

                // CONDITION EDITOR
                if (ImGui::BeginPopup("BreakpointCondition")) {

                    ImGui::Text(
                        "BREAKPOINT  %s",
                        formatHex(editingBreakpointAddress, 3).c_str()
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
                        &conditionRegisterIndex,
                        registerNames,
                        IM_ARRAYSIZE(registerNames)
                    );

                    ImGui::SetNextItemWidth(150.0f);

                    ImGui::Combo(
                        "Operator",
                        &conditionOperator,
                        operatorNames,
                        IM_ARRAYSIZE(operatorNames)
                    );

                    ImGui::SetNextItemWidth(150.0f);

                    ImGui::InputText(
                        "Value (hex)",
                        conditionValue,
                        sizeof(conditionValue)
                    );

                    if (!conditionMessage.empty()) {
                        ImGui::TextColored(
                            ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
                            "%s",
                            conditionMessage.c_str()
                        );
                    }

                    ImGui::Separator();

                    if (ImGui::Button("Apply", ImVec2(90.0f, 0.0f))) {

                        char* end = nullptr;

                        unsigned long value = std::strtoul(
                            conditionValue,
                            &end,
                            16
                        );

                        if (end == conditionValue ||
                            *end != '\0' ||
                            value > 0xFFFF) {

                            conditionMessage = "Enter a valid 16-bit hexadecimal value.";
                        }
                        else {
                            setBreakpointCondition(
                                breakpoints,
                                editingBreakpointAddress,
                                static_cast<std::uint8_t>(conditionRegisterIndex),
                                static_cast<ConditionOperator>(conditionOperator),
                                static_cast<std::uint16_t>(value)
                            );

                            ImGui::CloseCurrentPopup();
                        }
                    }

                    ImGui::SameLine();

                    if (ImGui::Button("Clear", ImVec2(90.0f, 0.0f))) {
                        clearBreakpointCondition(
                            breakpoints,
                            editingBreakpointAddress
                        );

                        ImGui::CloseCurrentPopup();
                    }

                    ImGui::EndPopup();
                }

                ImGui::PopID();


                    //ADDRESS / SELECTION
                    ImGui::TableSetColumnIndex(1);

                    std::string addressText = formatHex(address, 3);

                    if (isSelected) {
                        ImGui::PushStyleColor(
                            ImGuiCol_Header,
                            ImVec4(0.38f, 0.23f, 0.58f, 1.0f)
                        );
                    }

                    if (ImGui::Selectable(
                        addressText.c_str(),
                        isSelected,
                        ImGuiSelectableFlags_AllowDoubleClick
                    )) {
                        selectedAddress = currentAddress;
                    }

                    if (ImGui::IsItemHovered() &&
                        ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {

                        inspectionFollowsPC = false;
                        inspectedPC = currentAddress;

                        inspectedOpcode = static_cast<std::uint16_t>(
                            (cpu.memory[inspectedPC] << 8) |
                            cpu.memory[inspectedPC + 1]
                        );
                    }

                    if (scrollToCurrentPC && isCurrentPC) {
                        ImGui::SetScrollHereY(0.5f);
                        scrollToCurrentPC = false;
                    }

                    if (scrollToSelectedAddress && isSelected) {
                        ImGui::SetScrollHereY(0.5f);
                        scrollToSelectedAddress = false;
                    }

                    if (isSelected) {
                        ImGui::PopStyleColor();
                    }

                    //OPCODE
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%s", formatHex(opcode, 4).c_str());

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
                                formatHex(flow.target, 3).c_str()
                            )) {
                                inspectDestination(flow.target);
                            }
                            break;

                        case ControlFlowType::Call:
                            ImGui::TextDisabled("CALL");
                            ImGui::SameLine();

                            if (ImGui::SmallButton(
                                formatHex(flow.target, 3).c_str()
                            )) {
                                inspectDestination(flow.target);
                            }
                            break;

                        case ControlFlowType::ConditionalSkip:
                            ImGui::TextDisabled("NEXT");
                            ImGui::SameLine();

                            if (ImGui::SmallButton(
                                formatHex(flow.nextAddress, 3).c_str()
                            )) {
                                inspectDestination(flow.nextAddress);
                            }

                            ImGui::SameLine();

                            ImGui::TextDisabled("SKIP");
                            ImGui::SameLine();

                            if (ImGui::SmallButton(
                                formatHex(flow.skipAddress, 3).c_str()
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


        if (ImGui::BeginTabItem("Registers")) {
            //GENERAL REGISTERS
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
                    drawRegisterValue(i);

                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("V%X", i + 1);
                    ImGui::SameLine();
                    drawRegisterValue(i+1);

                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("V%X", i + 2);
                    ImGui::SameLine();
                   drawRegisterValue(i+2);

                    ImGui::TableNextColumn();
                    ImGui::TextDisabled("V%X", i + 3);
                    ImGui::SameLine();
                    drawRegisterValue(i+3);
                    
                }

                ImGui::EndTable();

                ImGui::PopStyleVar();
            }
            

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
                drawSPval(17, cpu.pc);

                // I
                ImGui::TableNextColumn();
                ImGui::TextDisabled("I");
                ImGui::SameLine();
                drawSPval(16, cpu.I);

                // SP
                ImGui::TableNextColumn();
                ImGui::TextDisabled("SP");
                ImGui::SameLine();
                drawSPval(18, cpu.sp);

                // DelayTimer
                ImGui::TableNextColumn();
                ImGui::TextDisabled("DT");
                ImGui::SameLine();
                drawSPval(19, cpu.delayTimer);
                // ST
                ImGui::TableNextColumn();
                ImGui::TextDisabled("ST");
                ImGui::SameLine();
                drawSPval(20, cpu.soundTimer);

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

                    const bool occupied =
                        i < cpu.sp;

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
                            formatHex(cpu.stack[i], 3).c_str()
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


        //memoy tab
        if (ImGui::BeginTabItem("Memory")) {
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

                for (std::uint32_t row = firstRow;
                    row < viewEnd;
                    row += 16) {

                    ImGui::TableNextRow();

                    //Address column
                    ImGui::TableSetColumnIndex(0);

                    ImGui::TextColored(
                        ImVec4(0.70f, 0.60f, 0.90f, 1.0f),
                        "%s",
                        formatHex(row, 3).c_str()
                    );

                    //Hex columns
                    for (int column = 0; column < 16; column++) {

                        std::uint32_t address = row + column;

                        ImGui::TableSetColumnIndex(column + 1);

                        if (address < viewStart || address >= viewEnd) {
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
                                formatHex(currentAddress, 3).c_str(),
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
                    formatHex(selectedMemoryAddress, 3).c_str()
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
                        formatHex(memoryWriteBreakpointAddress, 3).c_str()
                    );

                    ImGui::Separator();
                }
                //Main byte value.
                ImGui::TextDisabled("VALUE");

                ImGui::SameLine(75);

                ImGui::TextColored(
                    ImVec4(0.80f, 0.62f, 1.0f, 1.0f),
                    "%s",
                    formatHex(value, 2).c_str()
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
    if (ImGui::Button(isPaused ? "Continue" : "Pause")) {
        isPaused = !isPaused;
    }

    ImGui::SameLine();

    if (ImGui::Button("Step Back")) {
        isPaused = true;
        stepBackRequested = true;
    }

    ImGui::SameLine();

    if (ImGui::Button("Step Forward")) {
        isPaused = true;
        stepForwardRequested = true;
    }

    ImGui::SameLine();

    if (ImGui::Button("Reset")) {
        resetRequested = true;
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
        if (instructionsPerSecond > 60) {
            instructionsPerSecond -= 60;
        }
    }

    ImGui::SameLine();

    ImGui::Text("%d IPS", instructionsPerSecond);

    ImGui::SameLine();

    if (ImGui::Button("+")) {
        if (instructionsPerSecond < 6000) {
            instructionsPerSecond += 60;
        }
    }

    ImGui::End();
}


void shutdown(SDL_Window* window, SDL_Renderer* renderer){
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void finishImGuiFrame(SDL_Renderer* renderer) {
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(
        ImGui::GetDrawData(),
        renderer
    );

    SDL_RenderPresent(renderer);
}

void render(SDL_Renderer* renderer, const std::uint8_t [HEIGHT][WIDTH]) {
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    SDL_RenderClear(renderer);

    finishImGuiFrame(renderer);
}



bool handleEvents(inputSample& sample, int& instructionsPerSecond, bool& isPaused, bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev) != 0) {
        ImGui_ImplSDL2_ProcessEvent(&ev);

        if (ev.type == SDL_QUIT) {
            return false;
        }

        bool captureKeyboard = ImGui::GetIO().WantTextInput;//checking input req

        if (ev.type == SDL_KEYDOWN && ev.key.repeat == 0) {

            if (!captureKeyboard) {
                int key = getKey(ev.key.keysym.sym);

                if (key != -1) {
                    std::uint16_t mask =
                        static_cast<std::uint16_t>(1u << key);

                    sample.held |= mask;
                    sample.pressed |= mask;
                }

                switch (ev.key.keysym.sym) {
                    case SDLK_p:
                        isPaused = !isPaused;
                        break;

                    case SDLK_BACKSPACE:
                        resetRequested = true;
                        break;

                    case SDLK_MINUS:
                        if (instructionsPerSecond > 60)
                            instructionsPerSecond -= 60;
                        break;

                    case SDLK_EQUALS:
                        if (instructionsPerSecond < 6000)
                            instructionsPerSecond += 60;
                        break;

                    case SDLK_LEFTBRACKET:
                        stepBackRequested = true;
                        break;

                    case SDLK_RIGHTBRACKET:
                        stepForwardRequested = true;
                        break;
                }
            }
        }
        else if (ev.type == SDL_KEYUP) {
            int key = getKey(ev.key.keysym.sym);

            if (key != -1) {
                std::uint16_t mask =
                    static_cast<std::uint16_t>(1u << key);

                sample.held &= static_cast<std::uint16_t>(~mask);
            }
        }
    }

    return true;
}



// PELIT splash screen

const std::uint8_t* splashGlyph(char c) {
    static const std::uint8_t P[] = {30,17,17,30,16,16,16};
    static const std::uint8_t E[] = {31,16,16,30,16,16,31};
    static const std::uint8_t L[] = {16,16,16,16,16,16,31};
    static const std::uint8_t I[] = {31,4,4,4,4,4,31};
    static const std::uint8_t T[] = {31,4,4,4,4,4,4};
    static const std::uint8_t R[] = {30,17,17,30,20,18,17};
    static const std::uint8_t H[] = {17,17,17,31,17,17,17};
    static const std::uint8_t U[] = {17,17,17,17,17,17,31};
    static const std::uint8_t S[] = {15,16,16,14,1,1,30};
    static const std::uint8_t C[] = {14,17,16,16,16,17,14};
    static const std::uint8_t A[] = {14,17,17,31,17,17,17};
    static const std::uint8_t M[] = {17,27,21,21,17,17,17};
    static const std::uint8_t O[] = {14,17,17,17,17,17,14};
    static const std::uint8_t F[] = {31,16,16,30,16,16,16};
    static const std::uint8_t D[] = {30,17,17,17,17,17,30};
    static const std::uint8_t N[] = {17,25,25,21,19,19,17};
    static const std::uint8_t G[] = {14,17,16,23,17,17,15};
    static const std::uint8_t W[] = {17,17,17,21,21,21,10};
    static const std::uint8_t V[] = {17,17,17,17,17,10,4};
    static const std::uint8_t Y[] = {17,17,10,4,4,4,4};
    static const std::uint8_t K[] = {17,18,20,24,20,18,17};
    static const std::uint8_t B[] = {30,17,17,30,17,17,30};
    static const std::uint8_t Zero[] = {14,17,19,21,25,17,14};
    static const std::uint8_t One[] = {4,12,4,4,4,4,14};
    static const std::uint8_t Two[] = {14,17,1,2,4,8,31};
    static const std::uint8_t Three[] = {30,1,1,14,1,1,30};
    static const std::uint8_t Eight[] = {14,17,17,14,17,17,14};
    static const std::uint8_t Dash[] = {0,0,0,31,0,0,0};
    static const std::uint8_t Apostrophe[] = {4,4,8,0,0,0,0};

    switch (c) {
        case 'P': return P;
        case 'E': return E;
        case 'L': return L;
        case 'I': return I;
        case 'T': return T;
        case 'R': return R;
        case 'H': return H;
        case 'U': return U;
        case 'S': return S;
        case 'C': return C;
        case 'A': return A;
        case 'M': return M;
        case 'O': return O;
        case 'F': return F;
        case 'D': return D;
        case 'N': return N;
        case 'G': return G;
        case 'W': return W;
        case 'V': return V;
        case 'Y': return Y;
        case 'K': return K;
        case 'B': return B;
        case '0': return Zero;
        case '1': return One;
        case '2': return Two;
        case '3': return Three;
        case '8': return Eight;
        case '-': return Dash;
        case '\'': return Apostrophe;
        default: return nullptr;
    }
}

void splashText(SDL_Renderer* renderer, const char* text, int x, int y, int scale) {

    for (int i = 0; text[i] != '\0'; i++) {
        const std::uint8_t* glyph = splashGlyph(text[i]);

        if (glyph != nullptr) {
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 5; col++) {
                    if (glyph[row] & (1 << (4 - col))) {
                        SDL_Rect pixel {
                            x + col * scale,
                            y + row * scale,
                            scale,
                            scale
                        };

                        SDL_RenderFillRect(renderer, &pixel);
                    }
                }
            }
        }

        x += 6 * scale;
    }
}

void splashCenteredText(SDL_Renderer* renderer, const char* text, int y, int scale) {

    int length = 0;

    while (text[length] != '\0') length++;

    int width = length * 6 * scale - scale;
    int x = (WIDTH * SCALE - width) / 2;

    splashText(renderer, text, x, y, scale);
}

bool showSplash(SDL_Renderer* renderer) {
    SDL_RenderSetLogicalSize(
        renderer,
        WIDTH * SCALE,
        HEIGHT * SCALE
    );

    Uint64 start = SDL_GetPerformanceCounter();
    Uint64 frequency = SDL_GetPerformanceFrequency();

    bool running = true;
    bool skip = false;

    while (running && !skip) {
        SDL_Event ev;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            }
            else if (ev.type == SDL_KEYDOWN ||
                     ev.type == SDL_MOUSEBUTTONDOWN) {
                skip = true;
            }
        }

        if (!running || skip) break;

        Uint64 now = SDL_GetPerformanceCounter();
        double elapsed = static_cast<double>(now - start) / frequency;

        // Background
        SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
        SDL_RenderClear(renderer);

        // Main panel
        SDL_Rect panel = {55, 35, 530, 250};

        SDL_SetRenderDrawColor(renderer, 34, 35, 45, 255);
        SDL_RenderFillRect(renderer, &panel);

        // Panel border
        SDL_SetRenderDrawColor(renderer, 65, 64, 82, 255);
        SDL_RenderDrawRect(renderer, &panel);

        // Top and bottom decorative lines
        SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
        SDL_RenderDrawLine(renderer, 100, 70, 540, 70);
        SDL_RenderDrawLine(renderer, 100, 230, 540, 230);

        // PELIT title
        SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
        splashCenteredText(renderer, "PELIT", 90, 6);

        // Subtitle
        SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
        splashCenteredText(renderer, "RITHUL'S CHIP 8", 155, 3);

        // Small description
        SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
        splashCenteredText(renderer, "A CHIP-8 DEBUGGER", 195, 2);

        // Pixel equaliser
        constexpr int BAR_COUNT = 19;
        constexpr int PIXEL_SIZE = 5;
        constexpr int PIXEL_GAP = 5;
        constexpr int MAX_HEIGHT = 7;

        const int totalWidth =
            BAR_COUNT * PIXEL_SIZE + (BAR_COUNT - 1) * PIXEL_GAP;

        const int startX = (WIDTH * SCALE - totalWidth) / 2;
        const int bottomY = 278;

        for (int i = 0; i < BAR_COUNT; i++) {
            double wave = std::sin(elapsed * 5.0 + i * 0.55);
            double secondaryWave = std::sin(elapsed * 3.2 - i * 0.35);

            int height = 1 + static_cast<int>(
                (wave + secondaryWave + 2.0) * 0.25 * (MAX_HEIGHT - 1)
            );

            for (int j = 0; j < height; j++) {
                SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);

                SDL_Rect pixel = {
                    startX + i * (PIXEL_SIZE + PIXEL_GAP),
                    bottomY - (j + 1) * PIXEL_SIZE,
                    PIXEL_SIZE,
                    PIXEL_SIZE
                };

                SDL_RenderFillRect(renderer, &pixel);
            }
        }
        
        SDL_RenderPresent(renderer);

        if (elapsed >= 20.0) break;

        SDL_Delay(16);
    }

    SDL_RenderSetLogicalSize(renderer, 0, 0);

    return running;
}


void renderFault(SDL_Renderer* renderer, const char* message) {
    SDL_RenderSetLogicalSize(
        renderer,
        WIDTH * SCALE,
        HEIGHT * SCALE
    );

    // Background
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    SDL_RenderClear(renderer);

    // Main panel
    SDL_Rect panel = {55, 55, 530, 210};

    SDL_SetRenderDrawColor(renderer, 34, 35, 45, 255);
    SDL_RenderFillRect(renderer, &panel);

    // Panel border
    SDL_SetRenderDrawColor(renderer, 65, 64, 82, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Decorative lines
    SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
    SDL_RenderDrawLine(renderer, 100, 90, 540, 90);
    SDL_RenderDrawLine(renderer, 100, 235, 540, 235);

    // Title
    SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
    splashCenteredText(renderer, "CPU FAULT", 110, 5);

    // Fault reason
    SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
    splashCenteredText(renderer, message, 160, 3);

    // Reset instruction
    SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
    splashCenteredText(renderer, "PRESS BACKSPACE", 205, 2);

    SDL_RenderSetLogicalSize(renderer, 0, 0);

    finishImGuiFrame(renderer);
}
