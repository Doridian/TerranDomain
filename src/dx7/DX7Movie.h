// DX7Movie: a Bink video, played by a thread of its own into a surface.
#ifndef DX7_DX7MOVIE_H
#define DX7_DX7MOVIE_H

#include "DX7Api.h"

#include "../lle/GEMovie.h"
#include "../lle/GERectangle.h"
#include "../lle/TSLocks.h"

struct BINK;
struct IDirectSound;
class FSFileSpec;
class GESurface;
class TSThread;

class DX7_API DX7Movie : public GEMovie {
public:
    DX7Movie(const FSFileSpec &file, U32 screen);
    // the rectangle isn't used, though it was meant to be
    DX7Movie(const FSFileSpec &file, U32 screen, GERectangle rectangle, bool isLooping);

    virtual UString GetFilename() const { return mFilename; }
    virtual bool GetIsLooping() const { return mPlayBinkParameter.mIsLooping; }
    virtual bool GetIsPlaying() const { return mIsPlaying; }
    virtual bool GetIsReady() const { return mIsReady; }
    virtual bool GetJustStarted() const { return mJustStarted; }
    virtual S32 RenderFrame();
    virtual void Stop();                // waits for the thread's end

private:
    virtual ~DX7Movie();

    S32 CreateFrameBuffer(BINK *bink);
    void Initialize(const FSFileSpec &file, U32 screen, bool isLooping);
    static U32 PlayBink(void *parameter);
    bool ShouldStop();

    // The names of the asserts: mPlayBinkParameter, mFrameAccess, mThread,
    // mFrameReadyEvent, mMovieStopped; the others are ours
    struct PlayBinkParameter {
        DX7Movie *mMovie;
        bool mIsLooping;
    } mPlayBinkParameter;
    TSCriticalSection *mFrameAccess;
    TSThread *mThread;
    TSEvent *mFrameReadyEvent;
    TSEvent *mMovieStopped;
    GESurface *mFrame;
    GERectangle mSource;
    GERectangle mDestination;
    UString mFilename;
    U32 mScreen;
    volatile bool mIsPlaying;
    volatile bool mIsStopping;
    volatile bool mIsFinished;
    volatile bool mIsReady;                      // a first frame is there
    volatile bool mJustStarted;
    bool mHasRectangle;

    static TSCriticalSection *sMovieCriticalSection;    // one plays at a time
    static IDirectSound *sDirectSoundInterface;
};

ASSERT_SIZE(DX7Movie, 0x60);

#endif
