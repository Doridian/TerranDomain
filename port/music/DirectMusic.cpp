// DirectMusic's objects, as far as SEConductor and SEScore use them: they pass on what they're asked to a Player.
// What else there is of the interfaces fails with E_NOTIMPL. That goes for what the engine could do but the game never
// asks for, too: segments beside the main one, those that wait for its end, and word of what has begun and ended.
#include "Player.h"

#include <atomic>
#include <math.h>
#include <time.h>

#include "Music.h"

#include "../silent/Media.h"
#include "../sound/Mixer.h"
#include "../../src/lle/DirectMusic.h"

static const HRESULT kNotThere = (HRESULT)0x80004001;           // E_NOTIMPL
static const HRESULT kNoInterface = (HRESULT)0x80004002;        // E_NOINTERFACE
static const HRESULT kFailed = (HRESULT)0x80004005;             // E_FAIL

template <class Interface>
class Counted : public Interface {
public:
    Counted() : mCount(1) {}
    virtual ~Counted() {}

    HRESULT QueryInterface(REFIID, void **made) override
    {
        *made = NULL;
        return kNoInterface;
    }
    ULONG AddRef() override { return ++mCount; }
    ULONG Release() override
    {
        ULONG left = --mCount;
        if (left == 0)
            delete this;
        return left;
    }

private:
    std::atomic<ULONG> mCount;
};

// The player as a source of the mixer's, while a performance is there
class MusicSource : public SoundSource {
public:
    MusicSource() : mPlayer((unsigned int)time(NULL)) { SoundAddSource(this); }
    ~MusicSource() { SoundRemoveSource(this); }
    void Mix(float *to, unsigned int frames) override { mPlayer.Mix(to, frames); }

    Player mPlayer;
};

// --- a piece

class Segment : public Counted<IDirectMusicSegment> {
public:
    explicit Segment(const std::shared_ptr<Piece> &piece) : mPiece(piece), mRepeats(0) {}

    HRESULT GetLength(MUSIC_TIME *length) override { *length = mPiece->mScore.mLength; return S_OK; }
    HRESULT GetRepeats(DWORD *repeats) override { *repeats = mRepeats; return S_OK; }
    HRESULT SetRepeats(DWORD repeats) override { mRepeats = repeats; return S_OK; }
    HRESULT SetParam(REFGUID type, DWORD, DWORD, MUSIC_TIME, LPVOID) override
    {
        return type == GUID_Download || type == GUID_Unload ? S_OK : kNotThere;     // the instruments come with the piece
    }

    HRESULT SetLength(MUSIC_TIME) override { return kNotThere; }
    HRESULT GetDefaultResolution(DWORD *) override { return kNotThere; }
    HRESULT SetDefaultResolution(DWORD) override { return kNotThere; }
    HRESULT GetTrack(REFGUID, DWORD, DWORD, IDirectMusicTrack **) override { return kNotThere; }
    HRESULT GetTrackGroup(IDirectMusicTrack *, DWORD *) override { return kNotThere; }
    HRESULT InsertTrack(IDirectMusicTrack *, DWORD) override { return kNotThere; }
    HRESULT RemoveTrack(IDirectMusicTrack *) override { return kNotThere; }
    HRESULT InitPlay(IDirectMusicSegmentState **, IDirectMusicPerformance *, DWORD) override { return kNotThere; }
    HRESULT GetGraph(IDirectMusicGraph **) override { return kNotThere; }
    HRESULT SetGraph(IDirectMusicGraph *) override { return kNotThere; }
    HRESULT AddNotificationType(REFGUID) override { return kNotThere; }
    HRESULT RemoveNotificationType(REFGUID) override { return kNotThere; }
    HRESULT GetParam(REFGUID, DWORD, DWORD, MUSIC_TIME, MUSIC_TIME *, LPVOID) override { return kNotThere; }
    HRESULT Clone(MUSIC_TIME, MUSIC_TIME, IDirectMusicSegment **) override { return kNotThere; }
    HRESULT SetStartPoint(MUSIC_TIME) override { return kNotThere; }
    HRESULT GetStartPoint(MUSIC_TIME *) override { return kNotThere; }
    HRESULT SetLoopPoints(MUSIC_TIME, MUSIC_TIME) override { return kNotThere; }
    HRESULT GetLoopPoints(MUSIC_TIME *, MUSIC_TIME *) override { return kNotThere; }
    HRESULT SetPChannelsUsed(DWORD, DWORD *) override { return kNotThere; }

    std::shared_ptr<Piece> mPiece;
    std::atomic<DWORD> mRepeats;
};

class SegmentState : public Counted<IDirectMusicSegmentState> {
public:
    explicit SegmentState(IDirectMusicSegment *segment) : mSegment(segment) { mSegment->AddRef(); }
    ~SegmentState() { mSegment->Release(); }

    HRESULT GetSegment(IDirectMusicSegment **segment) override
    {
        *segment = mSegment;            // without a reference more, which the engine wouldn't give back
        return S_OK;
    }
    HRESULT GetRepeats(DWORD *) override { return kNotThere; }
    HRESULT GetStartTime(MUSIC_TIME *) override { return kNotThere; }
    HRESULT GetSeek(MUSIC_TIME *) override { return kNotThere; }
    HRESULT GetStartPoint(MUSIC_TIME *) override { return kNotThere; }

private:
    IDirectMusicSegment *mSegment;
};

class Loader : public Counted<IDirectMusicLoader> {
public:
    HRESULT GetObject(DMUS_OBJECTDESC *description, REFIID, LPVOID *result) override
    {
        std::string name;
        for (const WCHAR *at = description->wszFileName; *at != 0; at++)
            name += (char)*at;
        std::shared_ptr<Piece> piece = mLoader.Load(name);
        if (piece == NULL)
            return kFailed;
        *result = static_cast<IDirectMusicSegment *>(new Segment(piece));
        return S_OK;
    }
    HRESULT SetSearchDirectory(REFGUID, WCHAR *path, BOOL) override
    {
        std::string folder;
        for (; *path != 0; path++)
            folder += (char)*path;
        mLoader.SetFolder(folder + "\\");
        return S_OK;
    }
    HRESULT EnableCache(REFGUID, BOOL) override { return S_OK; }

    HRESULT SetObject(DMUS_OBJECTDESC *) override { return kNotThere; }
    HRESULT ScanDirectory(REFGUID, WCHAR *, WCHAR *) override { return kNotThere; }
    HRESULT CacheObject(IDirectMusicObject *) override { return kNotThere; }
    HRESULT ReleaseObject(IDirectMusicObject *) override { return kNotThere; }
    HRESULT ClearCache(REFGUID) override { return kNotThere; }
    HRESULT EnumObject(REFGUID, DWORD, DMUS_OBJECTDESC *) override { return kNotThere; }

private:
    PieceLoader mLoader;
};

// --- the output

class Port : public Counted<IDirectMusicPort> {
public:
    explicit Port(const std::shared_ptr<MusicSource> &source) : mControl(source) {}

    HRESULT QueryInterface(REFIID wanted, void **made) override
    {
        if (wanted != IID_IKsControl)
            return Counted::QueryInterface(wanted, made);
        AddRef();
        mControl.mPort = this;
        *made = static_cast<IKsControl *>(&mControl);
        return S_OK;
    }
    HRESULT GetCaps(DMUS_PORTCAPS *caps) override
    {
        caps->dwClass = DMUS_PC_OUTPUTCLASS;
        caps->dwFlags = DMUS_PC_DLS;
        caps->dwMaxChannelGroups = 1;
        return S_OK;
    }
    HRESULT SetNumChannelGroups(DWORD) override { return S_OK; }
    HRESULT Activate(BOOL) override { return S_OK; }

    HRESULT PlayBuffer(IDirectMusicBuffer *) override { return kNotThere; }
    HRESULT SetReadNotificationHandle(HANDLE) override { return kNotThere; }
    HRESULT Read(IDirectMusicBuffer *) override { return kNotThere; }
    HRESULT DownloadInstrument(IDirectMusicInstrument *, IDirectMusicDownloadedInstrument **, DMUS_NOTERANGE *, DWORD) override
    {
        return kNotThere;
    }
    HRESULT UnloadInstrument(IDirectMusicDownloadedInstrument *) override { return kNotThere; }
    HRESULT GetLatencyClock(IReferenceClock **) override { return kNotThere; }
    HRESULT GetRunningStats(DMUS_SYNTHSTATS *) override { return kNotThere; }
    HRESULT Compact() override { return kNotThere; }
    HRESULT DeviceIoControl(DWORD, LPVOID, DWORD, LPVOID, DWORD, DWORD *, OVERLAPPED *) override { return kNotThere; }
    HRESULT GetNumChannelGroups(DWORD *) override { return kNotThere; }
    HRESULT SetChannelPriority(DWORD, DWORD, DWORD) override { return kNotThere; }
    HRESULT GetChannelPriority(DWORD, DWORD, DWORD *) override { return kNotThere; }
    HRESULT SetDirectSound(IDirectSound *, IDirectSoundBuffer *) override { return kNotThere; }
    HRESULT GetFormat(WAVEFORMATEX *, DWORD *, DWORD *) override { return kNotThere; }

private:
    // the port's properties, a part of it
    class Control : public IKsControl {
    public:
        explicit Control(const std::shared_ptr<MusicSource> &source) : mPort(NULL), mSource(source), mEffects(DMUS_EFFECT_REVERB) {}

        HRESULT QueryInterface(REFIID wanted, void **made) override { return mPort->QueryInterface(wanted, made); }
        ULONG AddRef() override { return mPort->AddRef(); }
        ULONG Release() override { return mPort->Release(); }

        HRESULT KsProperty(KSPROPERTY *property, ULONG, LPVOID data, ULONG size, ULONG *) override
        {
            Player &player = mSource->mPlayer;
            if (property->Set == GUID_DMUS_PROP_Effects && size == sizeof(DWORD)) {
                if (property->Flags == KSPROPERTY_TYPE_GET)
                    *(DWORD *)data = mEffects;
                else {
                    mEffects = *(DWORD *)data;
                    player.SetReverb((mEffects & DMUS_EFFECT_REVERB) != 0);
                }
                return S_OK;
            }
            if (property->Flags != KSPROPERTY_TYPE_SET)
                return kNotThere;
            if (property->Set == GUID_DMUS_PROP_Volume && size == sizeof(LONG)) {
                player.SetVolume(powf(10.0f, *(LONG *)data / 2000.0f));         // hundredths of a decibel
                return S_OK;
            }
            if (property->Set == GUID_DMUS_PROP_WavesReverb && size == sizeof(DMUS_WAVES_REVERB_PARAMS)) {
                const DMUS_WAVES_REVERB_PARAMS &style = *(DMUS_WAVES_REVERB_PARAMS *)data;
                player.SetReverbStyle(style.fInGain, style.fReverbMix, style.fReverbTime / 1000.0f, style.fHighFreqRTRatio);
                return S_OK;
            }
            return kNotThere;
        }
        HRESULT KsMethod(KSPROPERTY *, ULONG, LPVOID, ULONG, ULONG *) override { return kNotThere; }
        HRESULT KsEvent(KSPROPERTY *, ULONG, LPVOID, ULONG, ULONG *) override { return kNotThere; }

        Port *mPort;

    private:
        std::shared_ptr<MusicSource> mSource;
        DWORD mEffects;
    };

    Control mControl;
};

class Music : public Counted<IDirectMusic> {
public:
    explicit Music(const std::shared_ptr<MusicSource> &source) : mSource(source) {}

    HRESULT GetDefaultPort(GUID *port) override { *port = GUID(); return S_OK; }
    HRESULT CreatePort(REFCLSID, DMUS_PORTPARAMS *, IDirectMusicPort **result, IUnknown *) override
    {
        *result = new Port(mSource);
        return S_OK;
    }
    HRESULT Activate(BOOL) override { return S_OK; }

    HRESULT EnumPort(DWORD, DMUS_PORTCAPS *) override { return kNotThere; }
    HRESULT CreateMusicBuffer(DMUS_BUFFERDESC *, IDirectMusicBuffer **, IUnknown *) override { return kNotThere; }
    HRESULT EnumMasterClock(DWORD, DMUS_CLOCKINFO *) override { return kNotThere; }
    HRESULT GetMasterClock(GUID *, IReferenceClock **) override { return kNotThere; }
    HRESULT SetMasterClock(REFGUID) override { return kNotThere; }
    HRESULT SetDirectSound(IDirectSound *, HWND) override { return kNotThere; }

private:
    std::shared_ptr<MusicSource> mSource;
};

// --- what plays

class Performance : public Counted<IDirectMusicPerformance> {
public:
    Performance() : mPlaying(NULL) {}
    ~Performance() { SetPlaying(NULL); }

    HRESULT Init(IDirectMusic **directMusic, IDirectSound *, HWND) override
    {
        mSource = std::make_shared<MusicSource>();
        *directMusic = new Music(mSource);
        return S_OK;
    }
    HRESULT PlaySegment(IDirectMusicSegment *segment, DWORD flags, __int64, IDirectMusicSegmentState **) override
    {
        if (flags & (DMUS_SEGF_SECONDARY | DMUS_SEGF_QUEUE))
            return kNotThere;
        Segment *playing = static_cast<Segment *>(segment);
        SetPlaying(playing);
        mSource->mPlayer.Play(playing->mPiece, playing->mRepeats);
        return S_OK;
    }
    void MoveTo(IDirectMusicSegment *segment)
    {
        Segment *playing = static_cast<Segment *>(segment);
        SetPlaying(playing);
        mSource->mPlayer.MoveTo(playing->mPiece, playing->mRepeats);
    }
    HRESULT Stop(IDirectMusicSegment *, IDirectMusicSegmentState *, MUSIC_TIME, DWORD) override
    {
        mSource->mPlayer.Stop();
        SetPlaying(NULL);
        return S_OK;
    }
    HRESULT GetTime(REFERENCE_TIME *, MUSIC_TIME *music) override { *music = 0; return S_OK; }
    HRESULT GetSegmentState(IDirectMusicSegmentState **state, MUSIC_TIME) override
    {
        std::lock_guard<std::mutex> lock(mLock);
        if (mPlaying == NULL || mSource->mPlayer.GetPlaying() == NULL)
            return kFailed;
        *state = new SegmentState(mPlaying);
        return S_OK;
    }
    HRESULT SetGlobalParam(REFGUID type, LPVOID parameter, DWORD) override
    {
        if (type == GUID_PerfMasterGrooveLevel)
            mSource->mPlayer.SetLevel(*(signed char *)parameter);
        return S_OK;
    }
    HRESULT CloseDown() override
    {
        SetPlaying(NULL);
        mSource->mPlayer.Stop();
        return S_OK;
    }
    HRESULT GetNotificationPMsg(DMUS_NOTIFICATION_PMSG **message) override { *message = NULL; return S_FALSE; }
    HRESULT SetNotificationHandle(HANDLE, REFERENCE_TIME) override { return S_OK; }
    HRESULT AddNotificationType(REFGUID) override { return S_OK; }
    HRESULT AddPort(IDirectMusicPort *) override { return S_OK; }
    HRESULT AssignPChannelBlock(DWORD, IDirectMusicPort *, DWORD) override { return S_OK; }

    HRESULT SetPrepareTime(DWORD) override { return kNotThere; }
    HRESULT GetPrepareTime(DWORD *) override { return kNotThere; }
    HRESULT SetBumperLength(DWORD) override { return kNotThere; }
    HRESULT GetBumperLength(DWORD *) override { return kNotThere; }
    HRESULT SendPMsg(DMUS_PMSG *) override { return kNotThere; }
    HRESULT MusicToReferenceTime(MUSIC_TIME, REFERENCE_TIME *) override { return kNotThere; }
    HRESULT ReferenceToMusicTime(REFERENCE_TIME, MUSIC_TIME *) override { return kNotThere; }
    HRESULT IsPlaying(IDirectMusicSegment *, IDirectMusicSegmentState *) override { return kNotThere; }
    HRESULT AllocPMsg(ULONG, DMUS_PMSG **) override { return kNotThere; }
    HRESULT FreePMsg(DMUS_PMSG *) override { return kNotThere; }
    HRESULT GetGraph(IDirectMusicGraph **) override { return kNotThere; }
    HRESULT SetGraph(IDirectMusicGraph *) override { return kNotThere; }
    HRESULT RemoveNotificationType(REFGUID) override { return kNotThere; }
    HRESULT RemovePort(IDirectMusicPort *) override { return kNotThere; }
    HRESULT AssignPChannel(DWORD, IDirectMusicPort *, DWORD, DWORD) override { return kNotThere; }
    HRESULT PChannelInfo(DWORD, IDirectMusicPort **, DWORD *, DWORD *) override { return kNotThere; }
    HRESULT DownloadInstrument(IDirectMusicInstrument *, DWORD, IDirectMusicDownloadedInstrument **, DMUS_NOTERANGE *, DWORD,
                               IDirectMusicPort **, DWORD *, DWORD *) override
    {
        return kNotThere;
    }
    HRESULT Invalidate(MUSIC_TIME, DWORD) override { return kNotThere; }
    HRESULT GetParam(REFGUID, DWORD, DWORD, MUSIC_TIME, MUSIC_TIME *, LPVOID) override { return kNotThere; }
    HRESULT SetParam(REFGUID, DWORD, DWORD, MUSIC_TIME, LPVOID) override { return kNotThere; }
    HRESULT GetGlobalParam(REFGUID, LPVOID, DWORD) override { return kNotThere; }
    HRESULT GetLatencyTime(REFERENCE_TIME *) override { return kNotThere; }
    HRESULT GetQueueTime(REFERENCE_TIME *) override { return kNotThere; }
    HRESULT AdjustTime(REFERENCE_TIME) override { return kNotThere; }
    HRESULT GetResolvedTime(REFERENCE_TIME, REFERENCE_TIME *, DWORD) override { return kNotThere; }
    HRESULT MIDIToMusic(BYTE, LPVOID, BYTE, BYTE, WORD *) override { return kNotThere; }
    HRESULT MusicToMIDI(WORD, LPVOID, BYTE, BYTE, BYTE *) override { return kNotThere; }
    HRESULT TimeToRhythm(MUSIC_TIME, DMUS_TIMESIGNATURE *, WORD *, BYTE *, BYTE *, short *) override { return kNotThere; }
    HRESULT RhythmToTime(WORD, BYTE, BYTE, short, DMUS_TIMESIGNATURE *, MUSIC_TIME *) override { return kNotThere; }

private:
    void SetPlaying(IDirectMusicSegment *segment)
    {
        std::lock_guard<std::mutex> lock(mLock);
        if (segment != NULL)
            segment->AddRef();
        if (mPlaying != NULL)
            mPlaying->Release();
        mPlaying = segment;
    }

    std::mutex mLock;
    IDirectMusicSegment *mPlaying;              // or what is to play next
    std::shared_ptr<MusicSource> mSource;
};

class Composer : public Counted<IDirectMusicComposer> {
public:
    HRESULT AutoTransition(IDirectMusicPerformance *performance, IDirectMusicSegment *to, WORD command, DWORD,
                           IDirectMusicChordMap *, IDirectMusicSegment **, IDirectMusicSegmentState **,
                           IDirectMusicSegmentState **) override
    {
        if (to == NULL || command != DMUS_COMMANDT_GROOVE)
            return kNotThere;
        static_cast<Performance *>(performance)->MoveTo(to);
        return S_OK;
    }

    HRESULT ComposeSegmentFromTemplate(IDirectMusicStyle *, IDirectMusicSegment *, WORD, IDirectMusicChordMap *,
                                       IDirectMusicSegment **) override
    {
        return kNotThere;
    }
    HRESULT ComposeSegmentFromShape(IDirectMusicStyle *, WORD, WORD, WORD, BOOL, BOOL, IDirectMusicChordMap *,
                                    IDirectMusicSegment **) override
    {
        return kNotThere;
    }
    HRESULT ComposeTransition(IDirectMusicSegment *, IDirectMusicSegment *, MUSIC_TIME, WORD, DWORD, IDirectMusicChordMap *,
                              IDirectMusicSegment **) override
    {
        return kNotThere;
    }
    HRESULT ComposeTemplateFromShape(WORD, WORD, BOOL, BOOL, WORD, IDirectMusicSegment **) override { return kNotThere; }
    HRESULT ChangeChordMap(IDirectMusicSegment *, BOOL, IDirectMusicChordMap *) override { return kNotThere; }
};

static bool Make(REFCLSID what, void **made)
{
    if (what == CLSID_DirectMusicLoader)
        *made = static_cast<IDirectMusicLoader *>(new Loader());
    else if (what == CLSID_DirectMusicComposer)
        *made = static_cast<IDirectMusicComposer *>(new Composer());
    else if (what == CLSID_DirectMusicPerformance)
        *made = static_cast<IDirectMusicPerformance *>(new Performance());
    else
        return false;
    return true;
}

void MusicRegister()
{
    gMakeObject = Make;
}
