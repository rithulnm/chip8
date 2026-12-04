#include "platform.hpp"
#include "cpu.hpp"

int main(int argc, char* argv[]){

    CPU cpu;

    if (!loadROM(cpu, "roms/ROM.chp8")) {
        return 1;
    }

    //SDL stuff

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!init(window, renderer)) return 1;

    bool isRunning = true;

    while(isRunning){
        isRunning = handleEvents();

        for (int i = 0; i < 10 && isRunning; i++) {
            if (!executeInstruction(cpu)) {
                isRunning = false;
            }
        }
        render(renderer, cpu.disp);
        SDL_Delay(16);
    }

    shutdown(window, renderer);
    return 0;
}
