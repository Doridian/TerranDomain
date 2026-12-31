// The sound plug-in in the place of src/mss, which has Miles do the work: src/lle/SPIM.h's functions, and a mixer of ours.
#ifndef TD_SOUND_MIXER_H
#define TD_SOUND_MIXER_H

enum { kSoundRate = 44100 };        // Miles' is 22050: the effects are at that, but the speech is at 44100

void SoundRegister();

// The next frames of all that plays, left and right after each other. For the output's thread.
void SoundMix(float *to, unsigned int frames);

// Output.cpp: the system's output, which calls SoundMix. Without one, time passes all the same.
bool SoundOpenOutput();
void SoundCloseOutput();

#endif
