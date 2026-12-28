// What src/mss asks DirectSound. See windows.h.
#ifndef TD_DSOUND_H
#define TD_DSOUND_H

#include "windows.h"

struct DSCAPS {
    DWORD dwSize, dwFlags, dwMinSecondarySampleRate, dwMaxSecondarySampleRate, dwPrimaryBuffers, dwMaxHwMixingAllBuffers,
        dwMaxHwMixingStaticBuffers, dwMaxHwMixingStreamingBuffers, dwFreeHwMixingAllBuffers,
        dwFreeHwMixingStaticBuffers, dwFreeHwMixingStreamingBuffers, dwMaxHw3DAllBuffers, dwMaxHw3DStaticBuffers,
        dwMaxHw3DStreamingBuffers, dwFreeHw3DAllBuffers, dwFreeHw3DStaticBuffers, dwFreeHw3DStreamingBuffers,
        dwTotalHwMemBytes, dwFreeHwMemBytes, dwMaxContigFreeHwMemBytes, dwUnlockTransferRateHwBuffers,
        dwPlayCpuOverheadSwBuffers, dwReserved1, dwReserved2;
};
struct IDirectSound : public IUnknown {
    virtual HRESULT CreateSoundBuffer(const void *, void **, IUnknown *) = 0;
    virtual HRESULT GetCaps(DSCAPS *) = 0;
};

#endif
