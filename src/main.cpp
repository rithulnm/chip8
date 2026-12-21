#include "platform.hpp"
#include "ui.hpp"
#include "ui/ui_common.hpp"
#include "audio.hpp"
#include "disassembler.hpp"
#include "machine.hpp"
#include "events.hpp"
#include "splash.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

const char* getFaultMessage(CPUFault fault) {
    switch (fault) {
        case CPUFault::StackOverflow:
            return "STACK OVERFLOW";

        case CPUFault::StackUnderflow:
            return "STACK UNDERFLOW";

        case CPUFault::PCOutOfRange:
            return "PC OUT OF RANGE";

        case CPUFault::UnknownOpcode:
            return "UNKNOWN OPCODE";

        case CPUFault::MemoryOutOfRange:
            return "MEMORY OUT OF RANGE";

        default:
            return "UNKNOWN FAULT";
    }
}

namespace{
    struct ChipConfig {
        const char* filename = nullptr;
        const char* preset = "chip48";
        bool hasCustomSeed = false;
        std::uint32_t customSeed = 0;
    };

    bool parseArgs(int argc, char* argv[], ChipConfig& config){
        if (argc < 2) {
            std::cerr << "Usage: ./build/chip8 <rom_path> [--preset <name>] [--seed <N>]\n";
            return false;
        }

        config.filename = argv[1];

        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--preset") {
                if (i + 1 >= argc) {
                    std::cerr << "Missing value for --preset\n";
                    return false;
                }
                config.preset = argv[++i];
            }
            else if (arg == "--seed") {
                if (i + 1 >= argc) {
                    std::cerr << "Missing value for --seed\n";
                    return false;
                }
                char* endPtr = nullptr;
                unsigned long parsed = std::strtoul(argv[++i], &endPtr, 0);
                if (*argv[i] == '\0' || *endPtr != '\0'){
                    std::cerr << "Invalid seed value\n";
                    return false;
                }
                config.customSeed = static_cast<std::uint32_t>(parsed);
                config.hasCustomSeed = true;
            }
            else {
                std::cerr << "Invalid option: " << arg << '\n';
                return false;
            }
        }
        return true;
    }

}
int main(int argc, char* argv[]) {
    ChipConfig config;
    if (!parseArgs(argc, argv, config)) return 1;

    CPU cpu;
    History history;
    Breakpoints breakpoints;
    EventControls controls;
    UIState uiState;
    std::uint16_t selectedMemoryAddress = PROGRAM_START;

    if (!setQuirks(cpu, config.preset)) {
        std::cerr << "Unknown preset\n";
        return 1;
    }

    cpu.presetLabel = config.preset;

    if (config.hasCustomSeed) {
        cpu.initialSeed = (config.customSeed == 0) ? 1u : config.customSeed;
        cpu.rng.reset(cpu.initialSeed);
    }
    else if (cpu.initialSeed == 0){
        cpu.initialSeed = 1u;
        cpu.rng.reset(cpu.initialSeed);
    }

    std::cout << "Preset: " << config.preset << '\n';
    std::cout << "Seed: 0x" << std::hex << std::setw(8) << std::setfill('0')
              << cpu.initialSeed << std::dec << std::setfill(' ') << '\n';

    if (!loadROM(cpu, config.filename)) {
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;
    if (!initAudio()) std::cerr << "Continuing without sound.\n";

    if (!showSplash(renderer)) {
        shutdownAudio();
        shutdown(window, renderer);
        return 0;
    }

    if (!initImGui(window, renderer)) {
        std::cerr << "Dear ImGui initialization failed.\n";
        shutdownAudio();
        shutdown(window, renderer);
        return 1;
    }

    bool isRunning = true;
    bool historyRequested = false;

    bool breakpointHit = false;
    bool skipBreakpointOnce = false;
    std::uint16_t breakpointAddress = 0;
    InputSample inputSample;

    bool memoryWriteBreakpointHit = false;
    std::uint16_t memoryWriteBreakpointAddress = 0;

    auto clearBreakpointState = [&]() {
        breakpointHit = false;
        skipBreakpointOnce = false;
        breakpointAddress = 0;
        memoryWriteBreakpointHit = false;
        memoryWriteBreakpointAddress = 0;
    };

    Uint64 frequency = SDL_GetPerformanceFrequency();
    Uint64 previousCounter = SDL_GetPerformanceCounter();

    double frameAccumulator = 0.0;
    double frameInterval = static_cast<double>(frequency) / 60.0;
    constexpr int maxFramesPerTick = 6;

    auto dump = [&](const char* tag) {
        if (cpu.pc >= MEMORY_SIZE - 1) return;
        
        std::uint16_t op = (cpu.memory[cpu.pc] << 8) | cpu.memory[cpu.pc + 1];
        std::cout << tag << " pc=0x" << std::hex << cpu.pc
                << " op=0x" << std::setw(4) << std::setfill('0') << op
                << std::dec << std::setfill(' ')
                << "  " << disassemble(op, cpu.quirks)
                << "  hash=" << hashState(cpu) << '\n'
                << "History: "
                << history.cursor << " / "
                << history.records.size() << '\n';
    };

    auto onResume = [&]() {
        syncInputSample(inputSample);
        if (breakpointHit) {
            if (cpu.pc == breakpointAddress) {
                skipBreakpointOnce = true;
            }
            breakpointHit = false;
        }

        if (memoryWriteBreakpointHit) {
            memoryWriteBreakpointHit = false;
            memoryWriteBreakpointAddress = 0;
        }
    };


    bool previousPaused = false;

    while (isRunning) {
        Uint64 frameStart = SDL_GetPerformanceCounter();
        Uint64 elapsed = frameStart - previousCounter;
        if (elapsed > frequency / 10) elapsed = frequency / 10;
        previousCounter = frameStart;

        isRunning = handleEvents(inputSample, controls);
        if (previousPaused != controls.isPaused) {
            frameAccumulator = 0.0;
            previousCounter = SDL_GetPerformanceCounter();
            elapsed = 0;

            if (previousPaused && !controls.isPaused) {
                onResume();
            }

            previousPaused = controls.isPaused;
        }

        if (controls.stepBackRequested) {
            clearBreakpointState();
            controls.isPaused = true;
            stepBack(cpu, inputSample, history);
            dump("B");
            controls.stepBackRequested = false;
            historyRequested = true;
        }

        if (controls.stepForwardRequested) {
            clearBreakpointState();
            controls.isPaused = true;
            std::uint32_t K = static_cast<std::uint32_t>(controls.instructionsPerSecond / 60);

            if (history.cursor < history.records.size()){
                stepForward(cpu, inputSample, history);
            }
            else {
                recordStep(cpu, K, inputSample, history);
            }
            dump("F");
            controls.stepForwardRequested = false;
            historyRequested = true;
        }

        if (controls.resetRequested) {
            clearBreakpointState();
            frameAccumulator = 0.0;
            inputSample.clearPressed();

            history.records.clear();
            history.cursor = 0;

            resetCPU(cpu, config.filename);
            resetUIState(uiState);

            controls.isPaused = false;
            previousPaused = false;

            controls.resetRequested = false;
            continue;
        }

        if (historyRequested) {
            frameAccumulator = 0.0;
            previousCounter = SDL_GetPerformanceCounter();
            historyRequested = false;
        }

        if (!controls.isPaused && cpu.fault == CPUFault::None) {
            frameAccumulator += static_cast<double>(elapsed);

            int framesThisTick = 0;
            while (frameAccumulator >= frameInterval && framesThisTick < maxFramesPerTick && isRunning && !controls.isPaused) {
                std::uint32_t K = static_cast<std::uint32_t>(controls.instructionsPerSecond / 60);

                bool reachedBoundary = false;
                while (!reachedBoundary && cpu.fault == CPUFault::None && isRunning && !controls.isPaused) {
                    if (skipBreakpointOnce && cpu.pc != breakpointAddress) {
                        skipBreakpointOnce = false;
                    }
                    if (breakpointMatches(breakpoints, cpu, cpu.pc)) {
                        bool resumeFromBP = skipBreakpointOnce && cpu.pc == breakpointAddress;
                        if (!resumeFromBP) {
                            controls.isPaused = true;
                            breakpointHit = true;
                            breakpointAddress = cpu.pc;

                            std::cout << "Breakpoint hit at 0x" << std::hex << cpu.pc << std::dec << '\n';

                            dump("BREAK");
                            break;
                        }
                    }
                    bool instructionExecuted = false;
                    reachedBoundary = recordStep(cpu, K, inputSample, history, &instructionExecuted);

                    if (instructionExecuted) {
                        std::uint16_t hitAddress = 0;

                        if (memoryWriteBreakpointMatches(breakpoints, cpu, &hitAddress)) {
                            controls.isPaused = true;
                            memoryWriteBreakpointHit = true;
                            memoryWriteBreakpointAddress = hitAddress;

                            std::cout << "Memory write breakpoint hit at 0x"
                                    << std::hex << hitAddress << std::dec << '\n';

                            dump("MEMORY WRITE");
                            break;
                        }
                    }

                    if (skipBreakpointOnce && instructionExecuted) {
                        skipBreakpointOnce = false;
                    }
                }

                frameAccumulator -= frameInterval;
                framesThisTick++;

                if (cpu.fault != CPUFault::None) {
                    std::cerr << "CPU Fault: " << getFaultMessage(cpu.fault) << '\n';
                    break;
                }
            }
        }
        else {
            frameAccumulator = 0.0;
        }

        if (cpu.fault != CPUFault::None) {
            setSound(false);
            renderFault(renderer, getFaultMessage(cpu.fault));
        }
        else {
            beginImGuiFrame(cpu, breakpoints, history, selectedMemoryAddress,
                controls, memoryWriteBreakpointHit, memoryWriteBreakpointAddress, uiState);

            if (previousPaused && !controls.isPaused) {
                onResume();
            }
            previousPaused = controls.isPaused;

            setSound(!controls.isPaused && cpu.soundTimer > 0);
            render(renderer);
        }

        Uint64 frameEnd = SDL_GetPerformanceCounter();
        double frameElapsed = static_cast<double>(frameEnd - frameStart);

        if (frameElapsed < frameInterval) {
            double remaining = frameInterval - frameElapsed;
            Uint32 delayMs = static_cast<Uint32>(remaining * 1000.0 / frequency);

            if (delayMs > 0) {
                SDL_Delay(delayMs);
            }
        }
    }

    shutdownAudio();
    shutdownImGui();
    shutdown(window, renderer);
    return 0;
}