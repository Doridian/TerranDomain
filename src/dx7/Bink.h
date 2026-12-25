// Bink, RAD Game Tools' video player, as far as DX7Movie uses it: our
// declarations of binkw32.dll's functions. A port plays the videos with
// something else.
#ifndef DX7_BINK_H
#define DX7_BINK_H

#include "../common/Types.h"

struct IDirectSound;

struct BINK {
    U32 Width;
    U32 Height;
    U32 Frames;
    U32 FrameNum;                   // from 1
    // more that isn't used
};

extern "C" {
typedef void *(__stdcall *BINKSNDSYSOPEN)(U32);

__declspec(dllimport) void __stdcall BinkClose(BINK *bink);
__declspec(dllimport) S32 __stdcall BinkCopyToBuffer(BINK *bink, void *buffer, U32 pitch, U32 height, U32 x, U32 y,
                                                     U32 flags);
__declspec(dllimport) S32 __stdcall BinkDDSurfaceType(void *surface);
__declspec(dllimport) S32 __stdcall BinkDoFrame(BINK *bink);
__declspec(dllimport) void __stdcall BinkNextFrame(BINK *bink);
__declspec(dllimport) BINK *__stdcall BinkOpen(const char *name, U32 flags);
__declspec(dllimport) void *__stdcall BinkOpenDirectSound(U32 directSound);
__declspec(dllimport) S32 __stdcall BinkSetSoundSystem(BINKSNDSYSOPEN open, U32 parameter);
__declspec(dllimport) S32 __stdcall BinkWait(BINK *bink);
}

#endif
