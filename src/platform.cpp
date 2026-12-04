#include "platform.hpp"
#include <iostream>



bool init(SDL_Window*& window,SDL_Renderer*& renderer){
    if (SDL_Init(SDL_INIT_VIDEO)<0){
        std::cout << "Video Init Error\n" << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }
    window = SDL_CreateWindow("CHIP8",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,WIDTH*SCALE,HEIGHT*SCALE,SDL_WINDOW_SHOWN);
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

void shutdown(SDL_Window* window, SDL_Renderer* renderer){
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int y = 0; y < HEIGHT; y++){
        for (int x = 0; x < WIDTH; x++){
            if (disp[y][x] == 1){
                SDL_Rect pixel = {
                    x * SCALE,
                    y * SCALE,
                    SCALE,
                    SCALE,
                };
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }

    SDL_RenderPresent(renderer);
}

bool handleEvents() {
    SDL_Event ev;

    while (SDL_PollEvent(&ev) != 0) {
        if (ev.type == SDL_QUIT) {
            return false;
        }
    }
    return true;
}