// A film, played as src/dx7's DX7Movie does: a thread of its own puts each picture on a surface when it's time, and
// RenderFrame copies the surface to the screen's.
#ifndef TD_RENDER_MOVIE_H
#define TD_RENDER_MOVIE_H

#include "../../src/lle/GEMovie.h"
#include "../../src/lle/GERectangle.h"
#include "../../src/lle/TSLocks.h"

class FSFileSpec;
class Film;
class GESurface;
class TSThread;

class RenderMovie : public GEMovie {
public:
    // NULL if it can't be played
    static RenderMovie *Open(const FSFileSpec &file, U32 screen, bool isLooping);

    virtual UString GetFilename() const { return mFilename; }
    virtual bool GetIsLooping() const { return mIsLooping; }
    virtual bool GetIsPlaying() const { return mIsPlaying; }
    virtual bool GetIsReady() const { return mIsReady; }
    virtual bool GetJustStarted() const { return mJustStarted; }
    virtual S32 RenderFrame();
    virtual void Stop();                    // waits for the thread's end

private:
    RenderMovie(Film *film, const UString &filename, U32 screen, bool isLooping);
    virtual ~RenderMovie();

    static U32 Play(void *movie);
    void PlayFrames();

    Film *mFilm;
    GESurface *mFrame;
    TSCriticalSection *mFrameAccess;
    TSThread *mThread;
    TSEvent *mFrameReadyEvent;
    TSEvent *mStoppedEvent;
    UString mFilename;
    U32 mScreen;
    bool mIsLooping;
    volatile bool mIsPlaying;
    volatile bool mIsStopping;
    volatile bool mIsReady;                 // a first picture is there
    volatile bool mJustStarted;
};

#endif
