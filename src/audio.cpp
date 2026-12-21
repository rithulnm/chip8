#include "audio.hpp"
#include <SDL.h>
#include <iostream>

namespace{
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
};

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
        std::cout << "Audio Device Error: " << SDL_GetError() << '\n';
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
