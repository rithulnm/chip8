#include "platform.hpp"
#include "cpu.hpp"
#include <iostream>

int main(int argc, char* argv[]){

    CPU cpu;
    const char* filename = "tests/7-beep.ch8";

    if (!loadROM(cpu, filename)) {
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;
    if (!initAudio()) std::cout << "Continuing without sound.\n";

    bool isRunning = true;
    bool isPaused = false;
    int instructionsPerFrame = 10;
    bool resetRequested = false;

    while(isRunning){
        isRunning = handleEvents(cpu.keys, cpu.keyPressed, instructionsPerFrame, isPaused, resetRequested);

        if (resetRequested) {
            if (!resetCPU(cpu, filename)) {
                isRunning = false;
            }

            isPaused = false;
            resetRequested = false;
            continue;
        }

        if (cpu.waitingForKey) handleKeyPress(cpu);

        if (!cpu.waitingForKey && !isPaused) {
            for (int i = 0; i < instructionsPerFrame && isRunning; i++) {
                if (!executeInstruction(cpu)) {
                    isRunning = false;
                    std::cout << "Stopped. pc=0x" << std::hex << cpu.pc
                    << " last opcode=0x"
                    << ((cpu.memory[cpu.pc - 2] << 8) | cpu.memory[cpu.pc - 1])
                    << std::dec << "\n";
                    //return 1;
                    break;
                }

                if (cpu.waitingForKey) break;
            }
        }


        if (!isPaused) tickTimers(cpu);
        setSound(!isPaused && cpu.soundTimer > 0);
        render(renderer, cpu.disp);
        SDL_Delay(16);
    }

    shutdownAudio();
    shutdown(window, renderer);
    return 0;
}
