#include "platform.hpp"
#include <iostream>
#include <cmath>
#include <cstdint>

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

bool handleEvents(std::array<bool, 16>& keys, std::array<bool, 16>& keysPressed, int& instructionsPerSecond, bool& isPaused, bool& resetRequested) {
    SDL_Event ev;

    while (SDL_PollEvent(&ev) != 0) {
        if (ev.type == SDL_QUIT) {
            return false;
        }
        else if (ev.type == SDL_KEYDOWN  && ev.key.repeat == 0) {
            switch (ev.key.keysym.sym){
                case SDLK_1:{
                    keys[0x1] = true;
                    keysPressed[0x1] = true;
                    break;
                }
                case SDLK_2:{
                    keys[0x2] = true;
                    keysPressed[0x2] = true;
                    break;
                }
                case SDLK_3:{
                    keys[0x3] = true;
                    keysPressed[0x3] = true;
                    break;
                }
                case SDLK_4:{
                    keys[0xC] = true;
                    keysPressed[0xC] = true;
                    break;
                }
                case SDLK_q:{
                    keys[0x4] = true;
                    keysPressed[0x4] = true;
                    break;
                }
                case SDLK_w:{
                    keys[0x5] = true;
                    keysPressed[0x5] = true;
                    break;
                }
                case SDLK_e:{
                    keys[0x6] = true;
                    keysPressed[0x6] = true;
                    break;
                }
                case SDLK_r:{
                    keys[0xD] = true;
                    keysPressed[0xD] = true;
                    break;
                }
                case SDLK_a:{
                    keys[0x7] = true;
                    keysPressed[0x7] = true;
                    break;
                }
                case SDLK_s:{
                    keys[0x8] = true;
                    keysPressed[0x8] = true;
                    break;
                }
                case SDLK_d:{
                    keys[0x9] = true;
                    keysPressed[0x9] = true;
                    break;
                }
                case SDLK_f:{
                    keys[0xE] = true;
                    keysPressed[0xE] = true;
                    break;
                }
                case SDLK_z:{
                    keys[0xA] = true;
                    keysPressed[0xA] = true;
                    break;
                }
                case SDLK_x:{
                    keys[0x0] = true;
                    keysPressed[0x0] = true;
                    break;
                }
                case SDLK_c:{
                    keys[0xB] = true;
                    keysPressed[0xB] = true;
                    break;
                }
                case SDLK_v:{
                    keys[0xF] = true;
                    keysPressed[0xF] = true;
                    break;
                }
                case SDLK_EQUALS:{
                    if (instructionsPerSecond < 6000)
                        instructionsPerSecond += 60;
                    break;
                }
                case SDLK_MINUS:{
                    if (instructionsPerSecond > 60)
                        instructionsPerSecond -= 60;
                    break;
                }
                case SDLK_p:{
                    isPaused = !isPaused;
                    break;
                }
                case SDLK_BACKSPACE:{
                    resetRequested = true;
                }
            }
        }
        else if (ev.type == SDL_KEYUP) {
            switch (ev.key.keysym.sym){
                case SDLK_1:{
                    keys[0x1] = false;
                    break;
                }
                case SDLK_2:{
                    keys[0x2] = false;
                    break;
                }
                case SDLK_3:{
                    keys[0x3] = false;
                    break;
                }
                case SDLK_4:{
                    keys[0xC] = false;
                    break;
                }
                case SDLK_q:{
                    keys[0x4] = false;
                    break;
                }
                case SDLK_w:{
                    keys[0x5] = false;
                    break;
                }
                case SDLK_e:{
                    keys[0x6] = false;
                    break;
                }
                case SDLK_r:{
                    keys[0xD] = false;
                    break;
                }
                case SDLK_a:{
                    keys[0x7] = false;
                    break;
                }
                case SDLK_s:{
                    keys[0x8] = false;
                    break;
                }
                case SDLK_d:{
                    keys[0x9] = false;
                    break;
                }
                case SDLK_f:{
                    keys[0xE] = false;
                    break;
                }
                case SDLK_z:{
                    keys[0xA] = false;
                    break;
                }
                case SDLK_x:{
                    keys[0x0] = false;
                    break;
                }
                case SDLK_c:{
                    keys[0xB] = false;
                    break;
                }
                case SDLK_v:{
                    keys[0xF] = false;
                    break;
                }
            }
        }
    }
    return true;
}