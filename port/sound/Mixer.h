// The sound plug-in in the place of src/mss, which has Miles do the work: src/lle/SPIM.h's functions, and a mixer of ours.
#ifndef TD_SOUND_MIXER_H
#define TD_SOUND_MIXER_H

enum { kSoundRate = 44100 };        // Miles' is 22050: the effects are at that, but the speech is at 44100

void SoundRegister();

// The next frames of all that plays, left and right after each other. For the output's thread.
void SoundMix(float *to, unsigned int frames);

// Something else that is heard, at its own level: a film. It adds its next frames to those that are there.
class SoundSource {
public:
    virtual ~SoundSource() {}
    virtual void Mix(float *to, unsigned int frames) = 0;
};

void SoundAddSource(SoundSource *source);
void SoundRemoveSource(SoundSource *source);        // it isn't called any more after this

// Output.cpp: the system's output, which calls SoundMix. Without one, time passes all the same.
bool SoundOpenOutput();
void SoundCloseOutput();

#endif
