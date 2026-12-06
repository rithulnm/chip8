#include "platform.hpp"
#include "cpu.hpp"
#include <iostream>

int main(int argc, char* argv[]){

    CPU cpu;

    if (!loadROM(cpu, "tests/6-keypad.ch8")) {
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;

    bool isRunning = true;

    while(isRunning){
        isRunning = handleEvents(cpu.keys, cpu.keyPressed);
        if (cpu.waitingForKey) handleKeyPress(cpu);

        if (!cpu.waitingForKey) {
            for (int i = 0; i < 10 && isRunning; i++) {
                if (!executeInstruction(cpu)) {
                    isRunning = false;
                    std::cout << "Stopped. pc=0x" << std::hex << cpu.pc
                    << " last opcode=0x"
                    << ((cpu.memory[cpu.pc - 2] << 8) | cpu.memory[cpu.pc - 1])
                    << std::dec << "\n";
                    return 1;
                }

                if (cpu.waitingForKey) break;
            }
        }


        tickTimers(cpu);
        render(renderer, cpu.disp);
        SDL_Delay(16);
    }

    shutdown(window, renderer);
    return 0;
}
