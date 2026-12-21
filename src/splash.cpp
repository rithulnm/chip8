#include "splash.hpp"
#include "constants.hpp"
#include "platform.hpp"
#include "ui.hpp"
#include <cmath>

namespace{
    const std::uint8_t* splashGlyph(char c) {
        static const std::uint8_t P[] = {30,17,17,30,16,16,16};
        static const std::uint8_t E[] = {31,16,16,30,16,16,31};
        static const std::uint8_t L[] = {16,16,16,16,16,16,31};
        static const std::uint8_t I[] = {31,4,4,4,4,4,31};
        static const std::uint8_t T[] = {31,4,4,4,4,4,4};
        static const std::uint8_t R[] = {30,17,17,30,20,18,17};
        static const std::uint8_t H[] = {17,17,17,31,17,17,17};
        static const std::uint8_t U[] = {17,17,17,17,17,17,31};
        static const std::uint8_t S[] = {15,16,16,14,1,1,30};
        static const std::uint8_t C[] = {14,17,16,16,16,17,14};
        static const std::uint8_t A[] = {14,17,17,31,17,17,17};
        static const std::uint8_t M[] = {17,27,21,21,17,17,17};
        static const std::uint8_t O[] = {14,17,17,17,17,17,14};
        static const std::uint8_t F[] = {31,16,16,30,16,16,16};
        static const std::uint8_t D[] = {30,17,17,17,17,17,30};
        static const std::uint8_t N[] = {17,25,25,21,19,19,17};
        static const std::uint8_t G[] = {14,17,16,23,17,17,15};
        static const std::uint8_t W[] = {17,17,17,21,21,21,10};
        static const std::uint8_t V[] = {17,17,17,17,17,10,4};
        static const std::uint8_t Y[] = {17,17,10,4,4,4,4};
        static const std::uint8_t K[] = {17,18,20,24,20,18,17};
        static const std::uint8_t B[] = {30,17,17,30,17,17,30};
        static const std::uint8_t Zero[] = {14,17,19,21,25,17,14};
        static const std::uint8_t One[] = {4,12,4,4,4,4,14};
        static const std::uint8_t Two[] = {14,17,1,2,4,8,31};
        static const std::uint8_t Three[] = {30,1,1,14,1,1,30};
        static const std::uint8_t Eight[] = {14,17,17,14,17,17,14};
        static const std::uint8_t Dash[] = {0,0,0,31,0,0,0};
        static const std::uint8_t Apostrophe[] = {4,4,8,0,0,0,0};

        switch (c) {
            case 'P': return P;
            case 'E': return E;
            case 'L': return L;
            case 'I': return I;
            case 'T': return T;
            case 'R': return R;
            case 'H': return H;
            case 'U': return U;
            case 'S': return S;
            case 'C': return C;
            case 'A': return A;
            case 'M': return M;
            case 'O': return O;
            case 'F': return F;
            case 'D': return D;
            case 'N': return N;
            case 'G': return G;
            case 'W': return W;
            case 'V': return V;
            case 'Y': return Y;
            case 'K': return K;
            case 'B': return B;
            case '0': return Zero;
            case '1': return One;
            case '2': return Two;
            case '3': return Three;
            case '8': return Eight;
            case '-': return Dash;
            case '\'': return Apostrophe;
            default: return nullptr;
        }
    }

    void splashText(SDL_Renderer* renderer, const char* text, int x, int y, int scale) {

        for (int i = 0; text[i] != '\0'; i++) {
            const std::uint8_t* glyph = splashGlyph(text[i]);

            if (glyph != nullptr) {
                for (int row = 0; row < 7; row++) {
                    for (int col = 0; col < 5; col++) {
                        if (glyph[row] & (1 << (4 - col))) {
                            SDL_Rect pixel {
                                x + col * scale,
                                y + row * scale,
                                scale,
                                scale
                            };

                            SDL_RenderFillRect(renderer, &pixel);
                        }
                    }
                }
            }

            x += 6 * scale;
        }
    }

    void splashCenteredText(SDL_Renderer* renderer, const char* text, int y, int scale) {

        int length = 0;

        while (text[length] != '\0') length++;

        int width = length * 6 * scale - scale;
        int x = (WIDTH * SCALE - width) / 2;

        splashText(renderer, text, x, y, scale);
    }
}

bool showSplash(SDL_Renderer* renderer) {
    SDL_RenderSetLogicalSize(
        renderer,
        WIDTH * SCALE,
        HEIGHT * SCALE
    );

    Uint64 start = SDL_GetPerformanceCounter();
    Uint64 frequency = SDL_GetPerformanceFrequency();

    bool running = true;
    bool skip = false;

    while (running && !skip) {
        SDL_Event ev;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            }
            else if (ev.type == SDL_KEYDOWN ||
                     ev.type == SDL_MOUSEBUTTONDOWN) {
                skip = true;
            }
        }

        if (!running || skip) break;

        Uint64 now = SDL_GetPerformanceCounter();
        double elapsed = static_cast<double>(now - start) / frequency;

        // Background
        SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
        SDL_RenderClear(renderer);

        // Main panel
        SDL_Rect panel = {55, 35, 530, 250};

        SDL_SetRenderDrawColor(renderer, 34, 35, 45, 255);
        SDL_RenderFillRect(renderer, &panel);

        // Panel border
        SDL_SetRenderDrawColor(renderer, 65, 64, 82, 255);
        SDL_RenderDrawRect(renderer, &panel);

        // Top and bottom decorative lines
        SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
        SDL_RenderDrawLine(renderer, 100, 70, 540, 70);
        SDL_RenderDrawLine(renderer, 100, 230, 540, 230);

        // PELIT title
        SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
        splashCenteredText(renderer, "PELIT", 90, 6);

        // Subtitle
        SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
        splashCenteredText(renderer, "RITHUL'S CHIP 8", 155, 3);

        // Small description
        SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
        splashCenteredText(renderer, "A CHIP-8 DEBUGGER", 195, 2);

        // Pixel equaliser
        constexpr int BAR_COUNT = 19;
        constexpr int PIXEL_SIZE = 5;
        constexpr int PIXEL_GAP = 5;
        constexpr int MAX_HEIGHT = 7;

        const int totalWidth = BAR_COUNT * PIXEL_SIZE + (BAR_COUNT - 1) * PIXEL_GAP;

        const int startX = (WIDTH * SCALE - totalWidth) / 2;
        const int bottomY = 278;

        for (int i = 0; i < BAR_COUNT; i++) {
            double wave = std::sin(elapsed * 5.0 + i * 0.55);
            double secondaryWave = std::sin(elapsed * 3.2 - i * 0.35);

            int height = 1 + static_cast<int>(
                (wave + secondaryWave + 2.0) * 0.25 * (MAX_HEIGHT - 1)
            );

            for (int j = 0; j < height; j++) {
                SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);

                SDL_Rect pixel = {
                    startX + i * (PIXEL_SIZE + PIXEL_GAP),
                    bottomY - (j + 1) * PIXEL_SIZE,
                    PIXEL_SIZE,
                    PIXEL_SIZE
                };

                SDL_RenderFillRect(renderer, &pixel);
            }
        }
        
        SDL_RenderPresent(renderer);

        if (elapsed >= 20.0) break;

        SDL_Delay(16);
    }

    SDL_RenderSetLogicalSize(renderer, 0, 0);

    return running;
}

void renderFault(SDL_Renderer* renderer, const char* message) {
    SDL_RenderSetLogicalSize(
        renderer,
        WIDTH * SCALE,
        HEIGHT * SCALE
    );

    // Background
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    SDL_RenderClear(renderer);

    // Main panel
    SDL_Rect panel = {55, 55, 530, 210};

    SDL_SetRenderDrawColor(renderer, 34, 35, 45, 255);
    SDL_RenderFillRect(renderer, &panel);

    // Panel border
    SDL_SetRenderDrawColor(renderer, 65, 64, 82, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Decorative lines
    SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
    SDL_RenderDrawLine(renderer, 100, 90, 540, 90);
    SDL_RenderDrawLine(renderer, 100, 235, 540, 235);

    // Title
    SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
    splashCenteredText(renderer, "CPU FAULT", 110, 5);

    // Fault reason
    SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
    splashCenteredText(renderer, message, 160, 3);

    // Reset instruction
    SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
    splashCenteredText(renderer, "PRESS BACKSPACE", 205, 2);

    SDL_RenderSetLogicalSize(renderer, 0, 0);

    finishImGuiFrame(renderer);
}
