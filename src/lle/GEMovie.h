// GEMovie: a video that the renderer plays (lle's exports).
#ifndef LLE_GEMOVIE_H
#define LLE_GEMOVIE_H

#include "UReferenceCounter.h"
#include "UString.h"

class LLE_API GEMovie : public UReferenceCounter {
public:
    virtual UString GetFilename() const = 0;
    virtual bool GetIsLooping() const = 0;
    virtual bool GetIsPlaying() const = 0;
    virtual bool GetIsReady() const = 0;
    virtual bool GetJustStarted() const = 0;
    virtual S32 RenderFrame() = 0;
    virtual void Stop() = 0;

protected:
    GEMovie() {}
    virtual ~GEMovie() {}
};

ASSERT_SIZE(GEMovie, 8);

#endif
