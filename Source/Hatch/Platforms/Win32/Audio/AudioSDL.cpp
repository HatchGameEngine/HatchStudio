#include <SDL2/SDL.h>

// Hatch Required includes
#include PLATFORM_SETTINGS
#include <Hatch/Primitives.h>
#include <Hatch/Types.h>

// Hatch Runtime includes
#include <Hatch/Audio.h>
#include <Hatch/Diagnostics.h>

namespace Audio {
    SDL_AudioDeviceID Device;
    SDL_AudioSpec     DeviceFormat;

    void   AudioCallback(void* data, Uint8* stream, int len) {
        RunPlaybacks((Sample*)stream);
    }

    // Implementations
    bool   PlatformInit() {
        Device = 0;

        SDL_AudioSpec options;
        memset(&options, 0, sizeof(options));

        options.freq = SAMPLE_RATE;
        options.format = AUDIO_S16;
        options.samples = SAMPLE_READ;
        options.channels = SAMPLE_CHANNELS;
        options.callback = AudioCallback;
        if ((Device = SDL_OpenAudioDevice(NULL, false, &options, &DeviceFormat, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE)) == 0) {
            Diagnostics::SetError("SDL_OpenAudioDevice failed with error: %s", SDL_GetError());
            return false;
        }

        SAMPLE_RATE_MOD = (((Uint64)SAMPLE_RATE) << 8) / DeviceFormat.freq;

        SDL_PauseAudioDevice(Device, 0);
        return true;
    }
    void   PlatformDispose() {
        if (!Device)
            return;

        SDL_PauseAudioDevice(Device, 1);
        SDL_CloseAudioDevice(Device);
        Device = 0;
    }
    bool   Lock() {
        if (!Device)
            return false;

        SDL_LockAudioDevice(Device);
        return true;
    }
    void   Unlock() {
        if (!Device)
            return;

        SDL_UnlockAudioDevice(Device);
    }
}
