#include "Movie.h"

#include "Film.h"

#include <mmsystem.h>

#include "../platform/Platform.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/TSScheduler.h"
#include "../../src/lle/TSThread.h"

Film *(*gOpenFilm)(const char *file);

RenderMovie *RenderMovie::Open(const FSFileSpec &file, U32 screen, bool isLooping)
{
    UString name = file.GetVolume() + file.GetDirectory() + file.GetFile();
    Film *film = gOpenFilm != NULL ? gOpenFilm(PlatformFindFile(name).c_str()) : NULL;
    return film != NULL ? new RenderMovie(film, name, screen, isLooping) : NULL;
}

RenderMovie::RenderMovie(Film *film, const UString &filename, U32 screen, bool isLooping)
    : mFilm(film), mFrame(NULL), mThread(NULL), mFilename(filename), mScreen(screen), mIsLooping(isLooping),
      mIsPlaying(false), mIsStopping(false), mIsReady(false), mJustStarted(true)
{
    Reference();                            // the thread's
    TSScheduler::CreateCriticalSection(mFrameAccess);
    TSScheduler::CreateEvent(mFrameReadyEvent, false);
    TSScheduler::CreateEvent(mStoppedEvent, false);
    mStoppedEvent->Clear();
    TSScheduler::CreateThread(mThread, Play, this);
}

RenderMovie::~RenderMovie()
{
    TSScheduler::DestroyEvent(mStoppedEvent);
    TSScheduler::DestroyEvent(mFrameReadyEvent);
    TSScheduler::DestroyThread(mThread);
    TSScheduler::DestroyCriticalSection(mFrameAccess);
}

S32 RenderMovie::RenderFrame()
{
    if (!mJustStarted && !mIsPlaying)
        return kErrorNoMoreFiles;
    S32 result = keseOK;
    mFrameReadyEvent->Wait(INFINITE);
    mFrameAccess->Enter();
    if (mIsPlaying && mFrame != NULL) {
        GESurface *surface = GERasterizer::GetActiveRasterizer()->GetSecondarySurface(mScreen);
        GERectangle from(0.0f, 0.0f, (float)mFrame->GetWidth(), (float)mFrame->GetHeight());
        GERectangle where(0.0f, 0.0f, (float)surface->GetWidth(), (float)surface->GetHeight());
        result = mFrame->CopyTo(surface, from, where, false);
    }
    mFrameAccess->Leave();
    return result;
}

void RenderMovie::PlayFrames()
{
    DWORD start = timeGetTime();
    mFilm->StartSound();
    while (!mIsStopping) {
        if (!mFilm->ReadFrame()) {
            if (!mIsLooping)
                break;
            mFilm->Rewind();
            if (!mFilm->ReadFrame())
                break;
            start = timeGetTime();
            mFilm->StartSound();
        }
        S32 early;
        while (!mIsStopping && (early = (S32)(start + mFilm->GetFrameTime() - timeGetTime())) > 0)
            Sleep(min(early, 10));
        if (early < -100)
            continue;                       // too late for it
        mFrameAccess->Enter();
        if (mFrame->Lock() == keseOK) {
            mFilm->CopyFrame(mFrame->GetMemoryAddress(), mFrame->GetBytesPerRow());
            mFrame->Unlock();
            mIsReady = true;
            mFrameReadyEvent->Set();
        }
        mFrameAccess->Leave();
    }
}

U32 RenderMovie::Play(void *parameter)
{
    RenderMovie *movie = (RenderMovie *)parameter;
    GESurfaceDescription description;
    description.mType = kSurfacePlain;
    description.mPixelFormat = kPixelFormatX8R8G8B8;
    description.mPixelDepth = 32;
    description.mVolatility = 0;
    description.mWidth = movie->mFilm->GetWidth();
    description.mHeight = movie->mFilm->GetHeight();
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    S32 result = GERasterizer::GetActiveRasterizer()->GetScreen(movie->mScreen)->CreateSurface(description, &movie->mFrame);
    movie->mIsPlaying = true;
    movie->mJustStarted = false;
    if (result == keseOK)
        movie->PlayFrames();
    movie->mFrameAccess->Enter();
    movie->mIsPlaying = false;
    movie->mFrameReadyEvent->Set();
    if (movie->mFrame != NULL)
        movie->mFrame->Dereference();
    movie->mFrame = NULL;
    delete movie->mFilm;                    // and its sound with it
    movie->mFilm = NULL;
    movie->mFrameAccess->Leave();
    movie->mStoppedEvent->Set();
    movie->Dereference();
    return 0;
}

void RenderMovie::Stop()
{
    mIsStopping = true;
    mStoppedEvent->Wait(INFINITE);
    mStoppedEvent->Set();                   // for who asks again
}
