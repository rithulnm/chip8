#pragma once

#include <SDL2/SDL.h>

bool init(SDL_Window*& window, SDL_Renderer*& renderer);
void shutdown(SDL_Window* window, SDL_Renderer* renderer);
