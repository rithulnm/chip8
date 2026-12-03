#include <SDL.h>
#include <iostream>

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;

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