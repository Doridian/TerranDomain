#include <SDL3/SDL.h>

#include <stdio.h>
#include <vector>

#include "Mixer.h"

static SDL_AudioStream *sStream;

static void SDLCALL Fill(void *, SDL_AudioStream *stream, int needed, int)
{
    static std::vector<float> sFrames;
    unsigned int frames = (unsigned int)needed / (2 * sizeof(float)) + 1;
    sFrames.resize(frames * 2);
    SoundMix(sFrames.data(), frames);
    SDL_PutAudioStreamData(stream, sFrames.data(), (int)(frames * 2 * sizeof(float)));
}

static bool Open()
{
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, kSoundRate };
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        return false;
    sStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Fill, NULL);
    if (sStream == NULL) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }
    SDL_ResumeAudioStreamDevice(sStream);
    return true;
}

bool SoundOpenOutput()
{
    if (sStream != NULL || Open())
        return true;
    // a machine without sound: SDL's own that swallows it, so that sounds end
    fprintf(stderr, "sound: %s\n", SDL_GetError());
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    return Open();
}

void SoundCloseOutput()
{
    if (sStream == NULL)
        return;
    SDL_DestroyAudioStream(sStream);
    sStream = NULL;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
