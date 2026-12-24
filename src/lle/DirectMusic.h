// DirectMusic 7 as the engine uses it: VC6 has no headers for it, so what's
// needed of the API is declared here, by the API's names. Methods the engine
// doesn't call are there for their place in the vtable; types only they use
// stay incomplete.
#ifndef LLE_DIRECTMUSIC_H
#define LLE_DIRECTMUSIC_H

#ifndef PORT
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>
#include <unknwn.h>
#include <objidl.h>

typedef LONGLONG REFERENCE_TIME;
typedef LONG MUSIC_TIME;

struct IDirectSound;
struct IDirectSoundBuffer;
struct IReferenceClock;
struct IDirectMusicBand;
struct IDirectMusicBuffer;
struct IDirectMusicChordMap;
struct IDirectMusicDownloadedInstrument;
struct IDirectMusicGraph;
struct IDirectMusicInstrument;
struct IDirectMusicObject;
struct IDirectMusicPerformance;
struct IDirectMusicPort;
struct IDirectMusicSegment;
struct IDirectMusicSegmentState;
struct IDirectMusicTool;
struct IDirectMusicTrack;
struct DMUS_BUFFERDESC;
struct DMUS_CLOCKINFO;
struct DMUS_NOTERANGE;
struct DMUS_PMSG;
struct DMUS_SYNTHSTATS;
struct DMUS_TIMESIGNATURE;

DEFINE_GUID(CLSID_DirectMusicPerformance, 0xd2ac2881, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(CLSID_DirectMusicSegment, 0xd2ac2882, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(CLSID_DirectMusicComposer, 0xd2ac2890, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(CLSID_DirectMusicLoader, 0xd2ac2892, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);

DEFINE_GUID(IID_IKsControl, 0x28f54685, 0x06fd, 0x11d2, 0xb2, 0x7a, 0x00, 0xa0, 0xc9, 0x22, 0x31, 0x96);
DEFINE_GUID(IID_IDirectMusicComposer, 0xd2ac28bf, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(IID_IDirectMusicLoader, 0x2ffaaca2, 0x5dca, 0x11d2, 0xaf, 0xa6, 0x00, 0xaa, 0x00, 0x24, 0xd8, 0xb6);
DEFINE_GUID(IID_IDirectMusicPerformance, 0x07d43d03, 0x6523, 0x11d2, 0x87, 0x1d, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(IID_IDirectMusicSegment, 0xf96029a2, 0x4282, 0x11d2, 0x87, 0x17, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(IID_IDirectMusicSegmentState, 0xa3afdcc7, 0xd3ee, 0x11d1, 0xbc, 0x8d, 0x00, 0xa0, 0xc9, 0x22, 0xe6, 0xeb);

DEFINE_GUID(GUID_DirectMusicAllTypes, 0xd2ac2893, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_NOTIFICATION_SEGMENT, 0xd2ac2899, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_NOTIFICATION_PERFORMANCE, 0x81f75bc5, 0x4e5d, 0x11d2, 0xbc, 0xc7, 0x00, 0xa0, 0xc9, 0x22, 0xe6, 0xeb);
DEFINE_GUID(GUID_IDirectMusicStyle, 0xd2ac28a1, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_Download, 0xd2ac28a7, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_Unload, 0xd2ac28a8, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_PerfMasterGrooveLevel, 0xd2ac28b2, 0xb39b, 0x11d1, 0x87, 0x04, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_PerfAutoDownload, 0xfb09565b, 0x3631, 0x11d2, 0xbc, 0xb8, 0x00, 0xa0, 0xc9, 0x22, 0xe6, 0xeb);
DEFINE_GUID(GUID_DMUS_PROP_Effects, 0xcda8d611, 0x684a, 0x11d2, 0x87, 0x1e, 0x00, 0x60, 0x08, 0x93, 0xb1, 0xbd);
DEFINE_GUID(GUID_DMUS_PROP_Volume, 0xfedfae25, 0xe46e, 0x11d1, 0xaa, 0xce, 0x00, 0x00, 0xf8, 0x75, 0xac, 0x12);
DEFINE_GUID(GUID_DMUS_PROP_WavesReverb, 0x04cb5622, 0x32e5, 0x11d2, 0xaf, 0xa6, 0x00, 0xaa, 0x00, 0x24, 0xd8, 0xb6);

#define DMUS_S_PARTIALLOAD 0x08781091

#define DMUS_EFFECT_REVERB 0x1

#define DMUS_PC_OUTPUTCLASS 1
#define DMUS_PC_DLS 0x1

#define DMUS_PORTPARAMS_CHANNELGROUPS 0x2

#define DMUS_OBJ_CLASS 0x02
#define DMUS_OBJ_FILENAME 0x10

#define DMUS_NOTIFICATION_SEGSTART 0
#define DMUS_NOTIFICATION_SEGEND 1
#define DMUS_NOTIFICATION_SEGALMOSTEND 2
#define DMUS_NOTIFICATION_SEGABORT 4
#define DMUS_NOTIFICATION_MUSICSTARTED 0
#define DMUS_NOTIFICATION_MUSICSTOPPED 1

#define DMUS_SEGF_SECONDARY 0x80
#define DMUS_SEGF_QUEUE 0x100
#define DMUS_SEGF_DEFAULT 0x4000

#define DMUS_COMPOSEF_MEASURE 0x20
#define DMUS_COMPOSEF_MODULATE 0x1000
#define DMUS_COMPOSEF_LONG 0x2000

enum {
    DMUS_COMMANDT_GROOVE = 0,
    DMUS_COMMANDT_FILL = 1,
    DMUS_COMMANDT_INTRO = 2,
    DMUS_COMMANDT_BREAK = 3,
    DMUS_COMMANDT_END = 4,
    DMUS_COMMANDT_ENDANDINTRO = 5
};

struct DMUS_PORTCAPS {
    DWORD dwSize;
    DWORD dwFlags;
    GUID guidPort;
    DWORD dwClass;
    DWORD dwType;
    DWORD dwMemorySize;
    DWORD dwMaxChannelGroups;
    DWORD dwMaxVoices;
    DWORD dwMaxAudioChannels;
    DWORD dwEffectFlags;
    WCHAR wszDescription[128];
};

struct DMUS_PORTPARAMS {
    DWORD dwSize;
    DWORD dwValidParams;
    DWORD dwVoices;
    DWORD dwChannelGroups;
    DWORD dwAudioChannels;
    DWORD dwSampleRate;
    DWORD dwEffectFlags;
    BOOL fShare;
    DWORD dwFeatures;
};

struct DMUS_WAVES_REVERB_PARAMS {
    float fInGain;
    float fReverbMix;
    float fReverbTime;
    float fHighFreqRTRatio;
};

struct DMUS_VERSION {
    DWORD dwVersionMS;
    DWORD dwVersionLS;
};

struct DMUS_OBJECTDESC {
    DWORD dwSize;
    DWORD dwValidData;
    GUID guidObject;
    GUID guidClass;
    FILETIME ftDate;
    DMUS_VERSION vVersion;
    WCHAR wszName[64];
    WCHAR wszCategory[64];
    WCHAR wszFileName[MAX_PATH];
    LONGLONG llMemLength;
    BYTE *pbMemData;
    IStream *pStream;
};

struct DMUS_NOTIFICATION_PMSG {
    DWORD dwSize;
    REFERENCE_TIME rtTime;
    MUSIC_TIME mtTime;
    DWORD dwFlags;
    DWORD dwPChannel;
    DWORD dwVirtualTrackID;
    IDirectMusicTool *pTool;
    IDirectMusicGraph *pGraph;
    DWORD dwType;
    DWORD dwVoiceID;
    DWORD dwGroupID;
    IUnknown *punkUser;
    GUID guidNotificationType;
    DWORD dwNotificationOption;
    DWORD dwField1;
    DWORD dwField2;
};

// kernel streaming's properties, which a port has
struct KSPROPERTY {
    GUID Set;
    ULONG Id;
    ULONG Flags;
};

#define KSPROPERTY_TYPE_GET 1
#define KSPROPERTY_TYPE_SET 2

#undef INTERFACE
#define INTERFACE IKsControl
DECLARE_INTERFACE_(IKsControl, IUnknown)
{
    STDMETHOD(KsProperty)(THIS_ KSPROPERTY *property, ULONG propertyLength, LPVOID data, ULONG dataLength,
                          ULONG *bytesReturned) PURE;
    STDMETHOD(KsMethod)(THIS_ KSPROPERTY *method, ULONG methodLength, LPVOID data, ULONG dataLength,
                        ULONG *bytesReturned) PURE;
    STDMETHOD(KsEvent)(THIS_ KSPROPERTY *event, ULONG eventLength, LPVOID data, ULONG dataLength,
                       ULONG *bytesReturned) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusic
DECLARE_INTERFACE_(IDirectMusic, IUnknown)
{
    STDMETHOD(EnumPort)(THIS_ DWORD index, DMUS_PORTCAPS *caps) PURE;
    STDMETHOD(CreateMusicBuffer)(THIS_ DMUS_BUFFERDESC *description, IDirectMusicBuffer **buffer, IUnknown *outer) PURE;
    STDMETHOD(CreatePort)(THIS_ REFCLSID port, DMUS_PORTPARAMS *parameters, IDirectMusicPort **result,
                          IUnknown *outer) PURE;
    STDMETHOD(EnumMasterClock)(THIS_ DWORD index, DMUS_CLOCKINFO *info) PURE;
    STDMETHOD(GetMasterClock)(THIS_ GUID *clock, IReferenceClock **result) PURE;
    STDMETHOD(SetMasterClock)(THIS_ REFGUID clock) PURE;
    STDMETHOD(Activate)(THIS_ BOOL enable) PURE;
    STDMETHOD(GetDefaultPort)(THIS_ GUID *port) PURE;
    STDMETHOD(SetDirectSound)(THIS_ IDirectSound *directSound, HWND window) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicPort
DECLARE_INTERFACE_(IDirectMusicPort, IUnknown)
{
    STDMETHOD(PlayBuffer)(THIS_ IDirectMusicBuffer *buffer) PURE;
    STDMETHOD(SetReadNotificationHandle)(THIS_ HANDLE event) PURE;
    STDMETHOD(Read)(THIS_ IDirectMusicBuffer *buffer) PURE;
    STDMETHOD(DownloadInstrument)(THIS_ IDirectMusicInstrument *instrument,
                                  IDirectMusicDownloadedInstrument **downloaded, DMUS_NOTERANGE *ranges,
                                  DWORD count) PURE;
    STDMETHOD(UnloadInstrument)(THIS_ IDirectMusicDownloadedInstrument *instrument) PURE;
    STDMETHOD(GetLatencyClock)(THIS_ IReferenceClock **clock) PURE;
    STDMETHOD(GetRunningStats)(THIS_ DMUS_SYNTHSTATS *stats) PURE;
    STDMETHOD(Compact)(THIS) PURE;
    STDMETHOD(GetCaps)(THIS_ DMUS_PORTCAPS *caps) PURE;
    STDMETHOD(DeviceIoControl)(THIS_ DWORD code, LPVOID in, DWORD inSize, LPVOID out, DWORD outSize, DWORD *returned,
                               OVERLAPPED *overlapped) PURE;
    STDMETHOD(SetNumChannelGroups)(THIS_ DWORD count) PURE;
    STDMETHOD(GetNumChannelGroups)(THIS_ DWORD *count) PURE;
    STDMETHOD(Activate)(THIS_ BOOL enable) PURE;
    STDMETHOD(SetChannelPriority)(THIS_ DWORD group, DWORD channel, DWORD priority) PURE;
    STDMETHOD(GetChannelPriority)(THIS_ DWORD group, DWORD channel, DWORD *priority) PURE;
    STDMETHOD(SetDirectSound)(THIS_ IDirectSound *directSound, IDirectSoundBuffer *buffer) PURE;
    STDMETHOD(GetFormat)(THIS_ WAVEFORMATEX *format, DWORD *formatSize, DWORD *bufferSize) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicLoader
DECLARE_INTERFACE_(IDirectMusicLoader, IUnknown)
{
    STDMETHOD(GetObject)(THIS_ DMUS_OBJECTDESC *description, REFIID iid, LPVOID *result) PURE;
    STDMETHOD(SetObject)(THIS_ DMUS_OBJECTDESC *description) PURE;
    STDMETHOD(SetSearchDirectory)(THIS_ REFGUID type, WCHAR *path, BOOL clear) PURE;
    STDMETHOD(ScanDirectory)(THIS_ REFGUID type, WCHAR *extension, WCHAR *cacheFile) PURE;
    STDMETHOD(CacheObject)(THIS_ IDirectMusicObject *object) PURE;
    STDMETHOD(ReleaseObject)(THIS_ IDirectMusicObject *object) PURE;
    STDMETHOD(ClearCache)(THIS_ REFGUID type) PURE;
    STDMETHOD(EnableCache)(THIS_ REFGUID type, BOOL enable) PURE;
    STDMETHOD(EnumObject)(THIS_ REFGUID type, DWORD index, DMUS_OBJECTDESC *description) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicSegmentState
DECLARE_INTERFACE_(IDirectMusicSegmentState, IUnknown)
{
    STDMETHOD(GetRepeats)(THIS_ DWORD *repeats) PURE;
    STDMETHOD(GetSegment)(THIS_ IDirectMusicSegment **segment) PURE;
    STDMETHOD(GetStartTime)(THIS_ MUSIC_TIME *start) PURE;
    STDMETHOD(GetSeek)(THIS_ MUSIC_TIME *seek) PURE;
    STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME *start) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicSegment
DECLARE_INTERFACE_(IDirectMusicSegment, IUnknown)
{
    STDMETHOD(GetLength)(THIS_ MUSIC_TIME *length) PURE;
    STDMETHOD(SetLength)(THIS_ MUSIC_TIME length) PURE;
    STDMETHOD(GetRepeats)(THIS_ DWORD *repeats) PURE;
    STDMETHOD(SetRepeats)(THIS_ DWORD repeats) PURE;
    STDMETHOD(GetDefaultResolution)(THIS_ DWORD *resolution) PURE;
    STDMETHOD(SetDefaultResolution)(THIS_ DWORD resolution) PURE;
    STDMETHOD(GetTrack)(THIS_ REFGUID type, DWORD groups, DWORD index, IDirectMusicTrack **track) PURE;
    STDMETHOD(GetTrackGroup)(THIS_ IDirectMusicTrack *track, DWORD *groups) PURE;
    STDMETHOD(InsertTrack)(THIS_ IDirectMusicTrack *track, DWORD groups) PURE;
    STDMETHOD(RemoveTrack)(THIS_ IDirectMusicTrack *track) PURE;
    STDMETHOD(InitPlay)(THIS_ IDirectMusicSegmentState **state, IDirectMusicPerformance *performance, DWORD flags) PURE;
    STDMETHOD(GetGraph)(THIS_ IDirectMusicGraph **graph) PURE;
    STDMETHOD(SetGraph)(THIS_ IDirectMusicGraph *graph) PURE;
    STDMETHOD(AddNotificationType)(THIS_ REFGUID type) PURE;
    STDMETHOD(RemoveNotificationType)(THIS_ REFGUID type) PURE;
    STDMETHOD(GetParam)(THIS_ REFGUID type, DWORD groups, DWORD index, MUSIC_TIME time, MUSIC_TIME *next,
                        LPVOID parameter) PURE;
    STDMETHOD(SetParam)(THIS_ REFGUID type, DWORD groups, DWORD index, MUSIC_TIME time, LPVOID parameter) PURE;
    STDMETHOD(Clone)(THIS_ MUSIC_TIME start, MUSIC_TIME end, IDirectMusicSegment **segment) PURE;
    STDMETHOD(SetStartPoint)(THIS_ MUSIC_TIME start) PURE;
    STDMETHOD(GetStartPoint)(THIS_ MUSIC_TIME *start) PURE;
    STDMETHOD(SetLoopPoints)(THIS_ MUSIC_TIME start, MUSIC_TIME end) PURE;
    STDMETHOD(GetLoopPoints)(THIS_ MUSIC_TIME *start, MUSIC_TIME *end) PURE;
    STDMETHOD(SetPChannelsUsed)(THIS_ DWORD count, DWORD *channels) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicStyle
DECLARE_INTERFACE_(IDirectMusicStyle, IUnknown)
{
    STDMETHOD(GetBand)(THIS_ WCHAR *name, IDirectMusicBand **band) PURE;
    STDMETHOD(EnumBand)(THIS_ DWORD index, WCHAR *name) PURE;
    STDMETHOD(GetDefaultBand)(THIS_ IDirectMusicBand **band) PURE;
    STDMETHOD(EnumMotif)(THIS_ DWORD index, WCHAR *name) PURE;
    STDMETHOD(GetMotif)(THIS_ WCHAR *name, IDirectMusicSegment **segment) PURE;
    STDMETHOD(GetDefaultChordMap)(THIS_ IDirectMusicChordMap **chordMap) PURE;
    STDMETHOD(EnumChordMap)(THIS_ DWORD index, WCHAR *name) PURE;
    STDMETHOD(GetChordMap)(THIS_ WCHAR *name, IDirectMusicChordMap **chordMap) PURE;
    STDMETHOD(GetTimeSignature)(THIS_ DMUS_TIMESIGNATURE *signature) PURE;
    STDMETHOD(GetEmbellishmentLength)(THIS_ DWORD type, DWORD level, DWORD *minimum, DWORD *maximum) PURE;
    STDMETHOD(GetTempo)(THIS_ double *tempo) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicComposer
DECLARE_INTERFACE_(IDirectMusicComposer, IUnknown)
{
    STDMETHOD(ComposeSegmentFromTemplate)(THIS_ IDirectMusicStyle *style, IDirectMusicSegment *pattern, WORD activity,
                                          IDirectMusicChordMap *chordMap, IDirectMusicSegment **segment) PURE;
    STDMETHOD(ComposeSegmentFromShape)(THIS_ IDirectMusicStyle *style, WORD measures, WORD shape, WORD activity,
                                       BOOL intro, BOOL end, IDirectMusicChordMap *chordMap,
                                       IDirectMusicSegment **segment) PURE;
    STDMETHOD(ComposeTransition)(THIS_ IDirectMusicSegment *from, IDirectMusicSegment *to, MUSIC_TIME time,
                                 WORD command, DWORD flags, IDirectMusicChordMap *chordMap,
                                 IDirectMusicSegment **transition) PURE;
    STDMETHOD(AutoTransition)(THIS_ IDirectMusicPerformance *performance, IDirectMusicSegment *to, WORD command,
                              DWORD flags, IDirectMusicChordMap *chordMap, IDirectMusicSegment **transition,
                              IDirectMusicSegmentState **toState, IDirectMusicSegmentState **transitionState) PURE;
    STDMETHOD(ComposeTemplateFromShape)(THIS_ WORD measures, WORD shape, BOOL intro, BOOL end, WORD endLength,
                                        IDirectMusicSegment **pattern) PURE;
    STDMETHOD(ChangeChordMap)(THIS_ IDirectMusicSegment *segment, BOOL trackScale, IDirectMusicChordMap *chordMap) PURE;
};

#undef INTERFACE
#define INTERFACE IDirectMusicPerformance
DECLARE_INTERFACE_(IDirectMusicPerformance, IUnknown)
{
    STDMETHOD(Init)(THIS_ IDirectMusic **directMusic, IDirectSound *directSound, HWND window) PURE;
    STDMETHOD(PlaySegment)(THIS_ IDirectMusicSegment *segment, DWORD flags, __int64 start,
                           IDirectMusicSegmentState **state) PURE;
    STDMETHOD(Stop)(THIS_ IDirectMusicSegment *segment, IDirectMusicSegmentState *state, MUSIC_TIME time,
                    DWORD flags) PURE;
    STDMETHOD(GetSegmentState)(THIS_ IDirectMusicSegmentState **state, MUSIC_TIME time) PURE;
    STDMETHOD(SetPrepareTime)(THIS_ DWORD milliseconds) PURE;
    STDMETHOD(GetPrepareTime)(THIS_ DWORD *milliseconds) PURE;
    STDMETHOD(SetBumperLength)(THIS_ DWORD milliseconds) PURE;
    STDMETHOD(GetBumperLength)(THIS_ DWORD *milliseconds) PURE;
    STDMETHOD(SendPMsg)(THIS_ DMUS_PMSG *message) PURE;
    STDMETHOD(MusicToReferenceTime)(THIS_ MUSIC_TIME music, REFERENCE_TIME *time) PURE;
    STDMETHOD(ReferenceToMusicTime)(THIS_ REFERENCE_TIME time, MUSIC_TIME *music) PURE;
    STDMETHOD(IsPlaying)(THIS_ IDirectMusicSegment *segment, IDirectMusicSegmentState *state) PURE;
    STDMETHOD(GetTime)(THIS_ REFERENCE_TIME *time, MUSIC_TIME *music) PURE;
    STDMETHOD(AllocPMsg)(THIS_ ULONG size, DMUS_PMSG **message) PURE;
    STDMETHOD(FreePMsg)(THIS_ DMUS_PMSG *message) PURE;
    STDMETHOD(GetGraph)(THIS_ IDirectMusicGraph **graph) PURE;
    STDMETHOD(SetGraph)(THIS_ IDirectMusicGraph *graph) PURE;
    STDMETHOD(SetNotificationHandle)(THIS_ HANDLE event, REFERENCE_TIME minimum) PURE;
    STDMETHOD(GetNotificationPMsg)(THIS_ DMUS_NOTIFICATION_PMSG **message) PURE;
    STDMETHOD(AddNotificationType)(THIS_ REFGUID type) PURE;
    STDMETHOD(RemoveNotificationType)(THIS_ REFGUID type) PURE;
    STDMETHOD(AddPort)(THIS_ IDirectMusicPort *port) PURE;
    STDMETHOD(RemovePort)(THIS_ IDirectMusicPort *port) PURE;
    STDMETHOD(AssignPChannelBlock)(THIS_ DWORD block, IDirectMusicPort *port, DWORD group) PURE;
    STDMETHOD(AssignPChannel)(THIS_ DWORD channel, IDirectMusicPort *port, DWORD group, DWORD midiChannel) PURE;
    STDMETHOD(PChannelInfo)(THIS_ DWORD channel, IDirectMusicPort **port, DWORD *group, DWORD *midiChannel) PURE;
    STDMETHOD(DownloadInstrument)(THIS_ IDirectMusicInstrument *instrument, DWORD channel,
                                  IDirectMusicDownloadedInstrument **downloaded, DMUS_NOTERANGE *ranges, DWORD count,
                                  IDirectMusicPort **port, DWORD *group, DWORD *midiChannel) PURE;
    STDMETHOD(Invalidate)(THIS_ MUSIC_TIME time, DWORD flags) PURE;
    STDMETHOD(GetParam)(THIS_ REFGUID type, DWORD groups, DWORD index, MUSIC_TIME time, MUSIC_TIME *next,
                        LPVOID parameter) PURE;
    STDMETHOD(SetParam)(THIS_ REFGUID type, DWORD groups, DWORD index, MUSIC_TIME time, LPVOID parameter) PURE;
    STDMETHOD(GetGlobalParam)(THIS_ REFGUID type, LPVOID parameter, DWORD size) PURE;
    STDMETHOD(SetGlobalParam)(THIS_ REFGUID type, LPVOID parameter, DWORD size) PURE;
    STDMETHOD(GetLatencyTime)(THIS_ REFERENCE_TIME *time) PURE;
    STDMETHOD(GetQueueTime)(THIS_ REFERENCE_TIME *time) PURE;
    STDMETHOD(AdjustTime)(THIS_ REFERENCE_TIME amount) PURE;
    STDMETHOD(CloseDown)(THIS) PURE;
    STDMETHOD(GetResolvedTime)(THIS_ REFERENCE_TIME time, REFERENCE_TIME *resolved, DWORD flags) PURE;
    STDMETHOD(MIDIToMusic)(THIS_ BYTE value, LPVOID chord, BYTE playMode, BYTE level, WORD *music) PURE;
    STDMETHOD(MusicToMIDI)(THIS_ WORD music, LPVOID chord, BYTE playMode, BYTE level, BYTE *value) PURE;
    STDMETHOD(TimeToRhythm)(THIS_ MUSIC_TIME time, DMUS_TIMESIGNATURE *signature, WORD *measure, BYTE *beat,
                            BYTE *grid, short *offset) PURE;
    STDMETHOD(RhythmToTime)(THIS_ WORD measure, BYTE beat, BYTE grid, short offset, DMUS_TIMESIGNATURE *signature,
                            MUSIC_TIME *time) PURE;
};
#undef INTERFACE

#endif

#endif
