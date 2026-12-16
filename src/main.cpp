#include "platform.hpp"
#include "disassembler.hpp"
#include "machine.hpp"
#include <cstdint>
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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: ./build/chip8 <rom_path> [--preset <name>] [--seed <N>]\n";
        return 1;
    }

    const char* filename = argv[1];
    const char* preset = "chip48";
    bool hasCustomSeed = false;
    std::uint32_t customSeed = 0;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--preset") {
            if (i + 1 >= argc) {
                std::cout << "Missing value for --preset\n";
                return 1;
            }
            preset = argv[++i];
        }
        else if (arg == "--seed") {
            if (i + 1 >= argc) {
                std::cout << "Missing value for --seed\n";
                return 1;
            }
            char* endPtr = nullptr;
            unsigned long parsed = std::strtoul(argv[++i], &endPtr, 0);
            if (*argv[i] == '\0' || *endPtr != '\0') {
                std::cout << "Invalid seed value\n";
                return 1;
            }
            customSeed = static_cast<std::uint32_t>(parsed);
            hasCustomSeed = true;
        }
        else {
            std::cout << "Invalid option: " << arg << '\n';
            return 1;
        }
    }

    CPU cpu;
    History history;
    Breakpoints breakpoints;
    std::uint16_t selectedAddress = PROGRAM_START;
    std::uint16_t selectedMemoryAddress = PROGRAM_START;

    if (!setQuirks(cpu, preset)) {
        std::cout << "Unknown preset\n";
        return 1;
    }

    cpu.presetLabel = preset;

    if (hasCustomSeed) {
        cpu.initialSeed = (customSeed == 0) ? 1u : customSeed;
        cpu.rng.reset(cpu.initialSeed);
    }
    else if (cpu.initialSeed == 0) {
        cpu.initialSeed = 1u;
        cpu.rng.reset(cpu.initialSeed);
    }

    std::cout << "Preset: " << preset << '\n';
    std::cout << "Seed: 0x" << std::hex << std::setw(8) << std::setfill('0')
              << cpu.initialSeed << std::dec << std::setfill(' ') << '\n';

    if (!loadROM(cpu, filename)) {
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;
    if (!initAudio()) std::cout << "Continuing without sound.\n";

    if (!showSplash(renderer)) {
        shutdownAudio();
        shutdown(window, renderer);
        return 0;
    }

    if (!initImGui(window, renderer)) {
        std::cout << "Dear ImGui initialization failed.\n";
        shutdownAudio();
        shutdown(window, renderer);
        return 1;
    }

    bool isRunning = true;
    bool isPaused = false;
    int instructionsPerSecond = 600;

    bool resetRequested = false;
    bool stepBackRequested = false;
    bool stepForwardRequested = false;
    bool historyRequested = false;

    bool breakpointHit = false;
    bool skipBreakpointOnce = false;
    std::uint16_t breakpointAddress = 0;
    inputSample inputSample;

    bool memoryWriteBreakpointHit = false;
    std::uint16_t memoryWriteBreakpointAddress = 0;

    Uint64 frequency = SDL_GetPerformanceFrequency();
    Uint64 previousCounter = SDL_GetPerformanceCounter();

    double frameAccumulator = 0.0;
    double frameInterval = static_cast<double>(frequency) / 60.0;
    constexpr int maxFramesPerTick = 6;

    auto dump = [&](const char* tag) {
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
        if (breakpointHit) {
            if (cpu.pc == breakpointAddress) {
                skipBreakpointOnce = true;   // keep breakpointAddress, the skip needs it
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

        isRunning = handleEvents(inputSample, instructionsPerSecond, isPaused, resetRequested, stepBackRequested, stepForwardRequested);
        if (previousPaused != isPaused) {
            frameAccumulator = 0.0;
            previousCounter = SDL_GetPerformanceCounter();
            elapsed = 0;

            if (previousPaused && !isPaused) {
                onResume();
            }

            previousPaused = isPaused;
        }

        if (stepBackRequested) {
            memoryWriteBreakpointHit = false;
            memoryWriteBreakpointAddress = 0;
            isPaused = true;
            stepBack(cpu, inputSample, history);
            dump("B");
            stepBackRequested = false;
            historyRequested = true;

            breakpointHit = false;
            skipBreakpointOnce = false;
            breakpointAddress = 0;
        }

        if (stepForwardRequested) {
            memoryWriteBreakpointHit = false;
            memoryWriteBreakpointAddress = 0;
            isPaused = true;
            std::uint32_t K = static_cast<std::uint32_t>(instructionsPerSecond / 60);

            if (history.cursor < history.records.size()){
                stepForward(cpu, inputSample, history);
            }
            else {
                recordStep(cpu, K, inputSample, history);
            }
            dump("F");
            stepForwardRequested = false;
            historyRequested = true;

            breakpointHit = false;
            skipBreakpointOnce = false;
            breakpointAddress = 0;
        }

        if (resetRequested) {
            memoryWriteBreakpointHit = false;
            memoryWriteBreakpointAddress = 0;

            breakpointHit = false;
            breakpointAddress = 0;
            skipBreakpointOnce = false;

            frameAccumulator = 0.0;
            inputSample.clearPressed();

            history.records.clear();
            history.cursor = 0;

            resetCPU(cpu, filename);

            isPaused = false;
            previousPaused = false;

            resetRequested = false;
            continue;
        }

        if (historyRequested) {
            frameAccumulator = 0.0;
            previousCounter = SDL_GetPerformanceCounter();
            historyRequested = false;
        }

        if (!isPaused && cpu.fault == CPUFault::None) {
            frameAccumulator += static_cast<double>(elapsed);

            int framesThisTick = 0;
            while (frameAccumulator >= frameInterval && framesThisTick < maxFramesPerTick && isRunning && !isPaused) {
                std::uint32_t K = static_cast<std::uint32_t>(instructionsPerSecond / 60);

                bool reachedBoundary = false;
                while (!reachedBoundary && cpu.fault == CPUFault::None && isRunning && !isPaused) {
                    if (skipBreakpointOnce && cpu.pc != breakpointAddress) {
                        skipBreakpointOnce = false;
                    }
                    if (breakpointMatches(breakpoints, cpu, cpu.pc)) {
                        bool resumeFromBP = skipBreakpointOnce && cpu.pc == breakpointAddress;
                        if (!resumeFromBP) {
                            isPaused = true;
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
                            isPaused = true;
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
                    std::cout << "CPU Fault: " << getFaultMessage(cpu.fault) << '\n';
                    break;
                }
            }
        }
        else {
            frameAccumulator = 0.0;
        }

        beginImGuiFrame(cpu, breakpoints, history, selectedAddress, selectedMemoryAddress, 
            isPaused, resetRequested, stepBackRequested, stepForwardRequested, instructionsPerSecond,
            memoryWriteBreakpointHit, memoryWriteBreakpointAddress);

        if (previousPaused && !isPaused) {
            onResume();
        }

        previousPaused = isPaused;

        if (cpu.fault != CPUFault::None) {
            setSound(false);
            renderFault(renderer, getFaultMessage(cpu.fault));
        }
        else {
            setSound(!isPaused && cpu.soundTimer > 0);
            render(renderer, cpu.disp);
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