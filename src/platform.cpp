#include "platform.hpp"
#include "input.hpp"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

#include <vector>
#include <iostream>
#include <cmath>
#include <cstdint>

int getKey(SDL_Keycode key) {
    switch (key) {
        case SDLK_1: return 0x1;
        case SDLK_2: return 0x2;
        case SDLK_3: return 0x3;
        case SDLK_4: return 0xC;

        case SDLK_q: return 0x4;
        case SDLK_w: return 0x5;
        case SDLK_e: return 0x6;
        case SDLK_r: return 0xD;

        case SDLK_a: return 0x7;
        case SDLK_s: return 0x8;
        case SDLK_d: return 0x9;
        case SDLK_f: return 0xE;

        case SDLK_z: return 0xA;
        case SDLK_x: return 0x0;
        case SDLK_c: return 0xB;
        case SDLK_v: return 0xF;

        default: return -1;
    }
}

struct AudioData {
    bool playing = false;
    double phase = 0.0;
};

static AudioData audioData;
static SDL_AudioDeviceID audioDevice = 0;

void audioCallback(void* userdata, Uint8* stream, int length) {
    AudioData* data = static_cast<AudioData*>(userdata);

    Sint16* buffer = reinterpret_cast<Sint16*>(stream);
    int samples = length / sizeof(Sint16);

    const double frequency = 440.0;
    const double sampleRate = 44100.0;
    const double phaseIncrement = frequency / sampleRate;

    for (int i = 0; i < samples; i++) {
        if (data->playing) {
            buffer[i] = (data->phase < 0.5) ? 5000 : -5000;
            data->phase += phaseIncrement;

            if (data->phase >= 1.0)
                data->phase -= 1.0;
        }
        else {
            buffer[i] = 0;
        }
    }
}

bool initAudio() {
    SDL_AudioSpec want{};

    want.freq = 44100;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = audioCallback;
    want.userdata = &audioData;

    audioDevice = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);

    if (audioDevice == 0){
        std::cout << "Audio Device Error: "
                  << SDL_GetError() << '\n';
        return false;
    }

    SDL_PauseAudioDevice(audioDevice, 0);

    return true;
}

void setSound(bool playing) {
    if (audioDevice == 0) return;

    SDL_LockAudioDevice(audioDevice);
    audioData.playing = playing;
    SDL_UnlockAudioDevice(audioDevice);
}

void shutdownAudio() {
    if (audioDevice != 0){
        SDL_CloseAudioDevice(audioDevice);
        audioDevice = 0;
    }
}

bool init(SDL_Window*& window,SDL_Renderer*& renderer){
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)<0){
        std::cout << "Video/Audio Init Error\n" << SDL_GetError() << std::endl;
        SDL_Quit();
        return false;
    }
    window = SDL_CreateWindow("PELIT",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,WIDTH*SCALE,HEIGHT*SCALE,SDL_WINDOW_SHOWN);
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

bool initImGui(SDL_Window* window, SDL_Renderer* renderer){
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 5.0f;
    style.ScrollbarRounding = 5.0f;

    style.Colors[ImGuiCol_WindowBg]        = ImVec4(0.075f, 0.065f, 0.105f, 1.0f);
    style.Colors[ImGuiCol_TitleBg]         = ImVec4(0.12f, 0.09f, 0.18f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive]   = ImVec4(0.20f, 0.12f, 0.32f, 1.0f);
    style.Colors[ImGuiCol_FrameBg]         = ImVec4(0.14f, 0.12f, 0.19f, 1.0f);
    style.Colors[ImGuiCol_Button]          = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered]   = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive]    = ImVec4(0.50f, 0.30f, 0.75f, 1.0f);
    style.Colors[ImGuiCol_Header]          = ImVec4(0.30f, 0.18f, 0.48f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered]   = ImVec4(0.42f, 0.25f, 0.65f, 1.0f);
    style.Colors[ImGuiCol_CheckMark]       = ImVec4(0.70f, 0.50f, 1.0f, 1.0f);

    if (!ImGui_ImplSDL2_InitForSDLRenderer(window, renderer)) {
        ImGui::DestroyContext();
        return false;
    }

    if (!ImGui_ImplSDLRenderer2_Init(renderer)) {
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    return true;
}

void shutdownImGui() {
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void beginImGuiFrame() {
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    // Temporary window to verify that ImGui is working.
    ImGui::SetNextWindowPos(ImVec2(15.0f, 15.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(290.0f, 145.0f), ImGuiCond_FirstUseEver);

    ImGui::Begin("PELIT Debugger");

    ImGui::TextColored(
        ImVec4(0.70f, 0.50f, 1.0f, 1.0f),
        "DEBUGGER UI INITIALIZED"
    );

    ImGui::Separator();
    ImGui::Text("Dear ImGui is running.");
    ImGui::Text("CHIP-8 execution is unchanged.");

    ImGui::End();
}

void shutdown(SDL_Window* window, SDL_Renderer* renderer){
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void finishImGuiFrame(SDL_Renderer* renderer) {
    ImGui::Render();
    ImGui_ImplSDLRenderer2_RenderDrawData(
        ImGui::GetDrawData(),
        renderer
    );

    SDL_RenderPresent(renderer);
}

void render(SDL_Renderer* renderer, const std::uint8_t disp[HEIGHT][WIDTH]) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (disp[y][x] == 1) {
                SDL_Rect pixel = {
                    x * SCALE,
                    y * SCALE,
                    SCALE,
                    SCALE
                };

                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }

    finishImGuiFrame(renderer);
}


bool handleEvents(inputSample& sample, int& instructionsPerSecond, bool& isPaused, bool& resetRequested, bool& stepBackRequested, bool& stepForwardRequested){
    SDL_Event ev;
    

    while (SDL_PollEvent(&ev) != 0) {
        ImGui_ImplSDL2_ProcessEvent(&ev);

        if (ev.type == SDL_QUIT) {
            return false;
        }
        else if (ev.type == SDL_KEYDOWN && ev.key.repeat == 0) {
            if (ImGui::GetIO().WantCaptureKeyboard) {
                continue;
            }
            int key = getKey(ev.key.keysym.sym);

            if (key != -1) {
                std::uint16_t mask = static_cast<std::uint16_t>(1u << key);
                sample.held |= mask;
                sample.pressed |= mask;
            }

            switch (ev.key.keysym.sym) {
                case SDLK_p:
                    isPaused = !isPaused;
                    break;

                case SDLK_BACKSPACE:
                    resetRequested = true;
                    break;

                case SDLK_MINUS:
                    if (instructionsPerSecond > 60)
                        instructionsPerSecond -= 60;
                    break;

                case SDLK_EQUALS:
                    if (instructionsPerSecond < 6000)
                        instructionsPerSecond += 60;
                    break;
                
                case SDLK_LEFTBRACKET:
                    stepBackRequested = true;
                    break;

                case SDLK_RIGHTBRACKET:
                    stepForwardRequested = true;
                    break;
            }
        }
        else if (ev.type == SDL_KEYUP) {
            int key = getKey(ev.key.keysym.sym);

            if (key != -1) {
                std::uint16_t mask = static_cast<std::uint16_t>(1u << key);
                sample.held &= static_cast<std::uint16_t>(~mask);
            }
        }
    }
    return true;
}


// PELIT splash screen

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

bool showSplash(SDL_Renderer* renderer) {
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
        SDL_RenderDrawLine(renderer, 100, 250, 540, 250);

        // PELIT title
        SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
        splashCenteredText(renderer, "PELIT", 95, 9);

        // Subtitle
        SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
        splashCenteredText(renderer, "RITHUL'S CHIP 8", 180, 4);

        // Small description
        SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
        splashCenteredText(renderer, "A CHIP-8 EMULATOR", 220, 2);

        // Animated indicator
        int dotX = 310 + static_cast<int>(18 * std::sin(elapsed * 5));

        SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
        SDL_Rect dot = {dotX, 265, 20, 4};
        SDL_RenderFillRect(renderer, &dot);

        SDL_RenderPresent(renderer);

        

        if (elapsed >= 20.0) break;

        SDL_Delay(16);
    }

    return running;
}

void renderFault(SDL_Renderer* renderer, const char* message) {
    // Dark background
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    SDL_RenderClear(renderer);

    // Main panel
    SDL_Rect panel = {55, 65, 530, 190};

    SDL_SetRenderDrawColor(renderer, 34, 35, 45, 255);
    SDL_RenderFillRect(renderer, &panel);

    SDL_SetRenderDrawColor(renderer, 65, 64, 82, 255);
    SDL_RenderDrawRect(renderer, &panel);

    // Accent line
    SDL_SetRenderDrawColor(renderer, 139, 92, 246, 255);
    SDL_RenderDrawLine(renderer, 100, 105, 540, 105);

    // Title
    SDL_SetRenderDrawColor(renderer, 216, 204, 255, 255);
    splashCenteredText(renderer, "CPU FAULT", 125, 5);

    // Fault reason
    SDL_SetRenderDrawColor(renderer, 240, 237, 246, 255);
    splashCenteredText(renderer, message, 175, 3);

    // Reset instruction
    SDL_SetRenderDrawColor(renderer, 165, 162, 181, 255);
    splashCenteredText(renderer, "PRESS BACKSPACE", 215, 2);

    finishImGuiFrame(renderer);
}