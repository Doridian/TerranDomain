// winmm.dll's: timers, MCI for audio CDs, and the mixer for their volume. See windows.h.
#ifndef TD_MMSYSTEM_H
#define TD_MMSYSTEM_H

#include "windows.h"

struct WAVEFORMATEX;
typedef UINT MMRESULT;
typedef DWORD MCIERROR;
typedef UINT MCIDEVICEID;
struct HMIXEROBJ__;
typedef HMIXEROBJ__ *HMIXEROBJ;
#define MAKEFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | (DWORD)(BYTE)(b) << 8 | (DWORD)(BYTE)(c) << 16 | (DWORD)(BYTE)(d) << 24)

extern "C" {
//: time
#define TIMERR_NOERROR 0
#define TIME_ONESHOT 0x0000
#define TIME_PERIODIC 0x0001
#define TIME_CALLBACK_FUNCTION 0x0000
#define TIME_CALLBACK_EVENT_SET 0x0010
typedef void (*LPTIMECALLBACK)(UINT id, UINT message, uintptr_t what, uintptr_t, uintptr_t);
DWORD timeGetTime();
MMRESULT timeBeginPeriod(UINT milliseconds);
MMRESULT timeEndPeriod(UINT milliseconds);
MMRESULT timeSetEvent(UINT milliseconds, UINT resolution, LPTIMECALLBACK, uintptr_t what, UINT how);
MMRESULT timeKillEvent(UINT id);

//: CD audio
#define MM_MCINOTIFY 0x03b9
#define MCI_OPEN 0x0803
#define MCI_CLOSE 0x0804
#define MCI_PLAY 0x0806
#define MCI_SEEK 0x0807
#define MCI_STOP 0x0808
#define MCI_PAUSE 0x0809
#define MCI_SET 0x080d
#define MCI_STATUS 0x0814
#define MCI_NOTIFY_SUCCESSFUL 0x0001
#define MCI_NOTIFY 0x00000001
#define MCI_WAIT 0x00000002
#define MCI_TO 0x00000008
#define MCI_TRACK 0x00000010
#define MCI_STATUS_ITEM 0x00000100
#define MCI_SEEK_TO_START 0x00000100
#define MCI_SET_TIME_FORMAT 0x00000400
#define MCI_OPEN_TYPE_ID 0x00001000
#define MCI_OPEN_TYPE 0x00002000
#define MCI_STATUS_LENGTH 0x00000001
#define MCI_STATUS_NUMBER_OF_TRACKS 0x00000003
#define MCI_DEVTYPE_CD_AUDIO 516
#define MCI_FORMAT_MSF 2
#define MCI_FORMAT_TMSF 10
#define MCI_MSF_MINUTE(time) ((BYTE)(time))
#define MCI_MSF_SECOND(time) ((BYTE)((WORD)(time) >> 8))
#define MCI_MSF_FRAME(time) ((BYTE)((time) >> 16))
#define MCI_MAKE_MSF(m, s, f) ((DWORD)((BYTE)(m) | (WORD)(s) << 8 | (DWORD)(BYTE)(f) << 16))
#define MCI_MAKE_TMSF(t, m, s, f) ((DWORD)((BYTE)(t) | (WORD)(m) << 8 | (DWORD)((BYTE)(s) | (WORD)(f) << 8) << 16))
struct MCI_GENERIC_PARMS { uintptr_t dwCallback; };
struct MCI_OPEN_PARMS { uintptr_t dwCallback; MCIDEVICEID wDeviceID; LPCSTR lpstrDeviceType, lpstrElementName, lpstrAlias; };
struct MCI_PLAY_PARMS { uintptr_t dwCallback; DWORD dwFrom, dwTo; };
struct MCI_SEEK_PARMS { uintptr_t dwCallback; DWORD dwTo; };
struct MCI_SET_PARMS { uintptr_t dwCallback; DWORD dwTimeFormat, dwAudio; };
struct MCI_STATUS_PARMS { uintptr_t dwCallback; uintptr_t dwReturn; DWORD dwItem, dwTrack; };
MCIERROR mciSendCommand(MCIDEVICEID, UINT command, uintptr_t how, uintptr_t parameters);

#define AUXCAPS_CDAUDIO 1
struct AUXCAPS { WORD wMid, wPid; UINT vDriverVersion; CHAR szPname[32]; WORD wTechnology, wReserved1; DWORD dwSupport; };
UINT auxGetNumDevs();
MMRESULT auxGetDevCaps(UINT id, AUXCAPS *, UINT size);
MMRESULT auxGetVolume(UINT id, DWORD *);
MMRESULT auxSetVolume(UINT id, DWORD);

#define MIXERLINE_LINEF_ACTIVE 0x00000001
#define MIXERLINE_LINEF_SOURCE 0x80000000u
#define MIXERLINE_COMPONENTTYPE_SRC_DIGITAL 0x00001001
#define MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC 0x00001005
#define MIXERCONTROL_CONTROLTYPE_VOLUME 0x50030001
#define MIXER_GETLINEINFOF_DESTINATION 0x00000000
#define MIXER_GETLINEINFOF_SOURCE 0x00000001
#define MIXER_GETLINECONTROLSF_ONEBYTYPE 0x00000002
#define MIXER_GETCONTROLDETAILSF_VALUE 0x00000000
#define MIXER_SETCONTROLDETAILSF_VALUE 0x00000000
struct MIXERCAPS { WORD wMid, wPid; UINT vDriverVersion; CHAR szPname[32]; DWORD fdwSupport, cDestinations; };
struct MIXERLINE {
    DWORD cbStruct, dwDestination, dwSource, dwLineID, fdwLine;
    uintptr_t dwUser;
    DWORD dwComponentType, cChannels, cConnections, cControls;
    CHAR szShortName[16], szName[64];
    struct { DWORD dwType, dwDeviceID; WORD wMid, wPid; UINT vDriverVersion; CHAR szPname[32]; } Target;
};
struct MIXERCONTROL {
    DWORD cbStruct, dwControlID, dwControlType, fdwControl, cMultipleItems;
    CHAR szShortName[16], szName[64];
    union { struct { LONG lMinimum, lMaximum; }; struct { DWORD dwMinimum, dwMaximum; }; DWORD dwReserved[6]; } Bounds;
    union { DWORD cSteps, cbCustomData, dwReserved[6]; } Metrics;
};
struct MIXERLINECONTROLS {
    DWORD cbStruct, dwLineID;
    union { DWORD dwControlID, dwControlType; };
    DWORD cControls, cbmxctrl;
    MIXERCONTROL *pamxctrl;
};
struct MIXERCONTROLDETAILS {
    DWORD cbStruct, dwControlID, cChannels;
    union { HWND hwndOwner; DWORD cMultipleItems; };
    DWORD cbDetails;
    void *paDetails;
};
struct MIXERCONTROLDETAILS_UNSIGNED { DWORD dwValue; };
UINT mixerGetNumDevs();
MMRESULT mixerGetDevCaps(UINT id, MIXERCAPS *, UINT size);
MMRESULT mixerGetLineInfo(HMIXEROBJ, MIXERLINE *, DWORD how);
MMRESULT mixerGetLineControls(HMIXEROBJ, MIXERLINECONTROLS *, DWORD how);
MMRESULT mixerGetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS *, DWORD how);
MMRESULT mixerSetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS *, DWORD how);
}

#endif
