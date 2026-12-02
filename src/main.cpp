#include <iostream>
#include <cstdint>
#include <SDL.h>
#include <fstream>
#include <iomanip>


constexpr std::uint16_t MEMORY_SIZE = 4096;
constexpr std::uint16_t PROGRAM_START = 0x200;

bool init(SDL_Window*& window,SDL_Renderer*& renderer);

int main(int argc, char* argv[]){

    std::uint8_t disp[32][64] {0};

    /*//testing hahaha
    
    for (int i=0; i<32; i++){
        for(int j=0; j<64; j++){
            disp[i][j] = (i % 2 == 0) || (j % 3 == 0);
        }
    }*/

    std::uint8_t memory[MEMORY_SIZE] {};
    std::uint16_t pc = PROGRAM_START;



    std::ifstream fin("src/ROM.chp8", std::ios::binary);
    if (!fin) {
        std::cout << "Failed to open ROM\n";
        return 1;
    }

    fin.read(reinterpret_cast<char*>(&memory[PROGRAM_START]), MEMORY_SIZE - PROGRAM_START);
    std::streamsize bytesRead = fin.gcount();
    std::cout << "ROM loaded: " << bytesRead << " bytes\n";

    if (bytesRead == 0) {
        std::cout << "ROM is empty\n";
        return 1;
    }

    if (bytesRead % 2 != 0) {
        std::cout << "Invalid ROM: incomplete instruction\n";
        return 1;
    }
    while (pc < PROGRAM_START + bytesRead){
        std::uint16_t currentPC = pc;
        if (pc + 1 >= PROGRAM_START + bytesRead) {
            std::cout << "Incomplete instruction at: "
                      << pc << "\n";
            break;
        }
        std::uint16_t opcode = static_cast<std::uint16_t>((memory[pc] << 8) | memory[pc + 1]);
        pc += 2;

        std::cout << "PC: 0x" << std::uppercase << std::hex << std::setfill('0') << std::setw(4) << currentPC 
       << " | Opcode: 0x" << std::setw(4) << opcode << "\n";
    }

    //SDL stuff

    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!init(window, renderer)) return 1;

    bool isRunning = true;
    SDL_Event ev;

    while(isRunning){
        while(SDL_PollEvent(&ev) != 0){
            switch (ev.type){
                case SDL_QUIT:
                    isRunning = false;
                    break;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int y=0; y<32; y++){
            for(int x=0; x<64; x++){
                if (disp[y][x] == 1){
                    SDL_Rect pixel = {
                        x*10,
                        y*10,
                        10,
                        10,
                    };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);

        
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}

bool init(SDL_Window*& window,SDL_Renderer*& renderer){
    if (SDL_Init(SDL_INIT_VIDEO)<0){
        std::cout << "Video Init Error\n" << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }
    window = SDL_CreateWindow("CHIP8",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,320,SDL_WINDOW_SHOWN);
    if (window == nullptr){
        std::cout << "Window Creation Error\n" << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer == nullptr){
        std::cout << "Renderer Creation Error\n" << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }
    return true;
}