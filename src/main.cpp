#include "platform.hpp"
#include "cpu.hpp"
#include <iostream>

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

int main(int argc, char* argv[]){
    CPU cpu;

    if (argc != 2 && argc != 4) {
        std::cout << "Usage: ./build/chip8 <rom_path> [--preset <name>]\n";
        return 1;
    }

    const char* filename = argv[1];
    const char* preset = "chip48";

    if (argc == 4) {
        if (std::string(argv[2]) != "--preset") {
            std::cout << "Invalid option\n";
            return 1;
        }

        preset = argv[3];
    }

    if (!setQuirks(cpu, preset)) {
        std::cout << "Unknown preset\n";
        return 1;
    }

    std::cout << "Preset: " << preset << '\n';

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

    bool isRunning = true;
    bool isPaused = false;
    int instructionsPerSecond = 600;
    bool resetRequested = false;

    Uint64 frequency = SDL_GetPerformanceFrequency();
    Uint64 previousCounter = SDL_GetPerformanceCounter();

    double timerAccumulator = 0.0;
    double instructionAccumulator = 0.0;
    double timerInterval = static_cast<double>(frequency) / 60.0;
    double frameInterval = static_cast<double>(frequency) / 60.0;

    while(isRunning){
        Uint64 frameStart = SDL_GetPerformanceCounter();
        Uint64 elapsed = frameStart - previousCounter;
        if (elapsed > frequency / 10) {
            elapsed = frequency / 10;
        }
        previousCounter = frameStart;

        bool wasPaused = isPaused;
        isRunning = handleEvents(cpu.keys, cpu.keyPressed, instructionsPerSecond, isPaused, resetRequested);
        if (wasPaused != isPaused) {
            timerAccumulator = 0.0;
            instructionAccumulator = 0.0;

            previousCounter = SDL_GetPerformanceCounter();
            elapsed = 0;
        }

        if (resetRequested) {
            timerAccumulator = 0.0;
            instructionAccumulator = 0.0;

            if (!resetCPU(cpu, filename)) {
                isRunning = false;
            }
            else {
                syncKeyboardState(cpu.keys);
            }

            isPaused = false;
            resetRequested = false;
            continue;
        }

        if (cpu.waitingForKey) handleKeyPress(cpu);

        if (cpu.fault == CPUFault::None && !cpu.waitingForKey && !isPaused) {
            if (cpu.drawWaiting && !cpu.drawReady) {
                instructionAccumulator = 0.0;
            }
            else {
                instructionAccumulator += static_cast<double>(elapsed) * instructionsPerSecond;

                while (instructionAccumulator >= frequency && isRunning) {
                    if (!executeInstruction(cpu)) {
                        std::cout << "CPU Fault: " << getFaultMessage(cpu.fault) << '\n';
                        break;
                    }

                    instructionAccumulator -= frequency;

                    if (cpu.waitingForKey || cpu.drawWaiting) break;
                }
            }
        }
        else {
            instructionAccumulator = 0.0;
        }


        if (cpu.fault == CPUFault::None && !isPaused) {
            timerAccumulator += static_cast<double>(elapsed);

            while (timerAccumulator >= timerInterval) {
                tickTimers(cpu);
                cpu.drawReady = true;
                timerAccumulator -= timerInterval;
            }
        }
        else {
            timerAccumulator = 0.0;
        }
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
    shutdown(window, renderer);
    return 0;
}
