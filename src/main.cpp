#include "platform.hpp"
#include "cpu.hpp"
#include <iostream>

int main(int argc, char* argv[]){

    CPU cpu;

    if (argc != 2 && argc != 4) {
        std::cout << "Usage: chip8 <rom_path> [--preset <name>]\n";
        return 1;
    }

    const char* filename = argv[1];
    if (argc == 4) {
        if (std::string(argv[2]) != "--preset") {
            std::cout << "Invalid option\n";
            return 1;
        }

        if (!setQuirks(cpu, argv[3])) {
            std::cout << "Unknown preset\n";
            return 1;
        }
    }

    if (!loadROM(cpu, filename)) {
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;
    if (!initAudio()) std::cout << "Continuing without sound.\n";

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

            isPaused = false;
            resetRequested = false;
            continue;
        }

        if (cpu.waitingForKey) handleKeyPress(cpu);

        if (!cpu.waitingForKey && !isPaused) {
            instructionAccumulator += static_cast<double>(elapsed) * instructionsPerSecond;
            while(instructionAccumulator >= frequency && isRunning) {
                if (!executeInstruction(cpu)) {
                    isRunning = false;
                    std::cout << "Stopped. pc=0x" << std::hex << cpu.pc
                              << " last opcode=0x"
                              << ((cpu.memory[cpu.pc - 2] << 8) | cpu.memory[cpu.pc - 1])
                              << std::dec << "\n";
                    //return 1;
                    break;
                }
                instructionAccumulator -= frequency;

                if (cpu.waitingForKey) break;
            }
        }
        else{
            instructionAccumulator = 0.0;
        }


        if (!isPaused) {
            timerAccumulator += static_cast<double>(elapsed);

            while (timerAccumulator >= timerInterval) {
                tickTimers(cpu);
                timerAccumulator -= timerInterval;
            }
        }
        else {
            timerAccumulator = 0.0;
        }
        setSound(!isPaused && cpu.soundTimer > 0);
        render(renderer, cpu.disp);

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
