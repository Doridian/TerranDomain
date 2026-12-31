// A machine without CD drives, volume controls and, unless port/music/ is there, DirectMusic.
#include <mmsystem.h>
#include <windows.h>

#include "Media.h"

bool (*gMakeObject)(REFCLSID, void **);

extern "C" HRESULT CoCreateInstance(REFCLSID what, IUnknown *, DWORD, REFIID, void **made)
{
    if (gMakeObject != NULL && gMakeObject(what, made))
        return S_OK;
    *made = NULL;
    return 0x80040154;                      // no such class
}

MCIERROR mciSendCommand(MCIDEVICEID, UINT, uintptr_t, uintptr_t) { return 263; }       // no such device
UINT auxGetNumDevs() { return 0; }
MMRESULT auxGetDevCaps(UINT, AUXCAPS *, UINT) { return 2; }                             // bad number, all of these
MMRESULT auxGetVolume(UINT, DWORD *) { return 2; }
MMRESULT auxSetVolume(UINT, DWORD) { return 2; }
UINT mixerGetNumDevs() { return 0; }
MMRESULT mixerGetDevCaps(UINT, MIXERCAPS *, UINT) { return 2; }
MMRESULT mixerGetLineInfo(HMIXEROBJ, MIXERLINE *, DWORD) { return 2; }
MMRESULT mixerGetLineControls(HMIXEROBJ, MIXERLINECONTROLS *, DWORD) { return 2; }
MMRESULT mixerGetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS *, DWORD) { return 2; }
MMRESULT mixerSetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS *, DWORD) { return 2; }
