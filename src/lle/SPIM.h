// What a sound plug-in exports besides what every plug-in does (PIMModule.h):
// SEMixer's functions, by the same names with SPIM before them. All are
// extern "C", from the names the plug-in and SEMixer's constructor have.
#ifndef LLE_SPIM_H
#define LLE_SPIM_H

#include "../common/Types.h"

class FSFileSpec;
class GEWindow;
class SESample;
struct IDirectSound;

// Three words that nobody reads or writes: its fields are not known.
struct SEChannelDescription {
    U32 mUnused[3];
};

// what IsChannelBusyPlaying returns; the names are ours
enum {
    kSEChannelBusy = 5,
    kSEChannelFree = 6
};

typedef S32 (*SPIMActivateMixerFunction)();
typedef S32 (*SPIMCreateChannelsFunction)(U32 count, SEChannelDescription *description);
typedef S32 (*SPIMDeactivateMixerFunction)();
typedef void (*SPIMDeleteWaveDataFunction)(SESample *sample);
typedef S32 (*SPIMDestroyChannelsFunction)();
typedef S32 (*SPIMDuplicateSampleFunction)(const SESample &sample, SESample *&copy);
typedef U32 (*SPIMGetChannelCountFunction)();
typedef float (*SPIMGetCPUUsageFunction)();
typedef IDirectSound *(*SPIMGetDirectSoundInterfaceFunction)();
typedef U32 (*SPIMGetHighestTimerDelayFunction)();
typedef U32 (*SPIMGetMaximumChannelCountFunction)();
typedef S32 (*SPIMGetSamplePlayBackTimeFunction)(SESample *sample, S32 &total, S32 &left);
typedef U32 (*SPIMGetSampleOffsetFunction)(SESample *sample);
typedef float (*SPIMGetVolumeFunction)();
typedef void (*SPIMInitializeMixerFunction)(GEWindow *window);
typedef S32 (*SPIMIsChannelBusyPlayingFunction)(U32 channel);
typedef S32 (*SPIMLoadWaveDataFunction)(FSFileSpec *file, SESample *sample);
typedef S32 (*SPIMMixAheadFunction)();
typedef S32 (*SPIMPlayChannelFunction)(U32 channel);
typedef bool (*SPIMProcessMessageFunction)(U32 message, void *wParam, void *lParam);
typedef S32 (*SPIMSetChannelSampleFunction)(U32 channel, SESample *sample);
typedef S32 (*SPIMSetLatencyFunction)(U32 milliseconds);
typedef void (*SPIMSetSampleLoopingFunction)(SESample *sample, bool isLooping);
typedef S32 (*SPIMSetSampleOffsetFunction)(SESample *sample, U32 offset);
typedef S32 (*SPIMSetSamplePanFunction)(SESample *sample, float pan);
typedef S32 (*SPIMSetSamplePitchFunction)(SESample *sample, float pitch);
typedef S32 (*SPIMSetSampleVolumeFunction)(SESample *sample, float volume);
typedef S32 (*SPIMSetVolumeFunction)(float volume);
typedef S32 (*SPIMStopAllChannelsFunction)();
typedef S32 (*SPIMStopChannelFunction)(U32 channel);

#endif
