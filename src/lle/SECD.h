// SECD: a CD drive that plays audio CDs, through MCI (lle's exports).
#ifndef LLE_SECD_H
#define LLE_SECD_H

#include "../common/Platform.h"
#include "../common/StaticAssert.h"
#include "FSFileSpec.h"
#include "GEWindow.h"

#ifndef PORT
#include <mmsystem.h>
#endif

#include <vector>

// How a drive's volume is set; the names are ours.
enum {
    kSECDNoVolume = 1,
    kSECDAuxVolume = 2,         // an auxiliary device's, both channels alike
    kSECDMixerVolume = 3        // a control of the mixer's
};

struct SECDVolumeControl {
    MIXERCONTROLDETAILS mDetails;
    MIXERCONTROLDETAILS_UNSIGNED mValue;    // what the details point at
    U32 mType;
    U32 mMinimum;
    U32 mMaximum;
    HMIXEROBJ mMixer;
    U32 mAuxDevice;
};

struct SECDTime {
    U32 mMinute;
    U32 mSecond;
};

class LLE_API SECD {
public:
    static U32 GetCount() { return sCDs.size(); }
    static S32 GetCD(U32 index, SECD *&cd);
    // the window that gets MM_MCINOTIFY, and passes its parameters on
    static void SetNotificationRecipient(GEWindow *window) { sWindow = window->GetOSRepresentation(); }
    static void Notify(unsigned int result, long device);

    bool GetHasVolumeControl() { return mVolume.mType != kSECDNoVolume; }
    U32 GetTrackCount();        // 0 while it's busy, too
    float GetVolume();          // 0 to 1
    bool IsBusy() const { return mIsBusy; }
    S32 Pause();
    S32 Play();                 // up to what the last seek set
    S32 SeekToTime(const SECDTime &time);
    S32 SeekToTrack(U32 track);     // from 1. Play stops at its end
    S32 SetVolume(float volume);
    S32 Stop();

private:
    friend void InitializeCDs(GEWindow *window);
    friend void SEShutdown(bool);

    SECD(U32 drive, unsigned int device, const SECDVolumeControl &volume);
    ~SECD();

    SECDVolumeControl mVolume;
    MCIDEVICEID mDevice;        // the open one: another after each stop
    U32 mEnd;                   // where Play stops, in the time format set
    U32 mDrive;
    volatile bool mIsBusy;

    static std::vector<SECD *> sCDs;
    static HWND sWindow;
};

ASSERT_SIZE(SECDVolumeControl, 0x30);
ASSERT_SIZE(SECD, 0x40);

#endif
