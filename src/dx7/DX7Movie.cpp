// DX7Movie: a Bink video, played by a thread of its own into a surface.
#include "DX7Movie.h"

#include "Bink.h"
#include "DX7Surface.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GERasterizer.h"
#include "../lle/SEMixer.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UMath.h"

#include <float.h>

// the project's directory in other letters than lle has it
#define SOURCE ("C:\\SSSI Development\\Low-Level Engine\\Graphics Engine\\DX7 Display Plug-ins\\Common\\DX7Movie.cpp")

TSCriticalSection *DX7Movie::sMovieCriticalSection;
IDirectSound *DX7Movie::sDirectSoundInterface = (IDirectSound *)0xffffffff;

DX7Movie::DX7Movie(const FSFileSpec &file, U32 screen)
{
    if (sMovieCriticalSection == NULL)
        TSScheduler::CreateCriticalSection(sMovieCriticalSection);
    Initialize(file, screen, false);
}

DX7Movie::DX7Movie(const FSFileSpec &file, U32 screen, GERectangle rectangle, bool isLooping)
{
    if (sMovieCriticalSection == NULL)
        TSScheduler::CreateCriticalSection(sMovieCriticalSection);
    mHasRectangle = true;
    mDestination = rectangle;
    Initialize(file, screen, isLooping);        // clears mHasRectangle
}

DX7Movie::~DX7Movie()
{
    TSScheduler::DestroyEvent(mMovieStopped);
    TSScheduler::DestroyEvent(mFrameReadyEvent);
    TSScheduler::DestroyThread(mThread);
    TSScheduler::DestroyCriticalSection(mFrameAccess);
}

S32 DX7Movie::CreateFrameBuffer(BINK *bink)
{
    GESurfaceDescription description;
    GEScreen *screen = GERasterizer::GetActiveRasterizer()->GetScreen(mScreen);
    GESurface *surface = GERasterizer::GetActiveRasterizer()->GetSecondarySurface(mScreen);
    description.mType = kSurfacePlain;
    description.mPixelFormat = surface->GetPixelFormat();
    description.mPixelDepth = surface->GetPixelDepth();
    description.mVolatility = 0;
    description.mWidth = bink->Width;
    description.mHeight = bink->Height;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    if (!mHasRectangle)
        mDestination = GERectangle(0.0f, 0.0f, (float)description.mWidth, (float)description.mHeight);
    S32 result = screen->CreateSurface(description, &mFrame);
    if (result == keseOK) {
        mSource.SetLeft(0.0f);
        mSource.SetTop(0.0f);
        mSource.SetRight((float)(S32)bink->Width);
        mSource.SetBottom((float)(S32)bink->Height);
    }
    return result;
}

void DX7Movie::Initialize(const FSFileSpec &file, U32 screen, bool isLooping)
{
    mFrame = NULL;
    mIsPlaying = false;
    mIsStopping = false;
    mIsFinished = false;
    mIsReady = false;
    mHasRectangle = false;
    mScreen = screen;
    mPlayBinkParameter.mMovie = this;
    mPlayBinkParameter.mIsLooping = isLooping;
    mJustStarted = true;
    mThread = NULL;
    sprintf(mFilename, "%s%s%s", (const char *)file.GetVolume(), (const char *)file.GetDirectory(),
            (const char *)file.GetFile());
    Reference();                                // the thread's
    ES_VERIFY_AT(SOURCE, 0xbb, TSScheduler::CreateCriticalSection(this->mFrameAccess) == keseOK);
    ES_VERIFY_AT(SOURCE, 0xbc, TSScheduler::CreateThread(this->mThread, DX7Movie::PlayBink, (void*)&(this->mPlayBinkParameter)) == keseOK);
    ES_VERIFY_AT(SOURCE, 0xbd, TSScheduler::CreateEvent(this->mFrameReadyEvent, false) == keseOK);
    ES_VERIFY_AT(SOURCE, 0xbe, TSScheduler::CreateEvent(this->mMovieStopped, false) == keseOK);
    mMovieStopped->Clear();
}

S32 DX7Movie::RenderFrame()
{
    S32 result = keseOK;
    GERectangle where;
    if (!mJustStarted && !mIsPlaying)
        result = kErrorNoMoreFiles;
    else {
        mFrameReadyEvent->Wait(INFINITE);
        mFrameAccess->Enter();
        GESurface *surface = GERasterizer::GetActiveRasterizer()->GetSecondarySurface(mScreen);
        if (mIsPlaying) {
            GESurface *frame = mFrame;
            if (frame != NULL) {
                frame->Reference();
                if (!mHasRectangle) {
                    where.SetLeft(0.0f);
                    where.SetTop(0.0f);
                    where.SetRight((float)(S32)surface->GetWidth());
                    where.SetBottom((float)(S32)surface->GetHeight());
                } else
                    where = mDestination;
                result = frame->CopyTo(surface, mSource, where, false);
                frame->Dereference();
            }
        }
        mFrameAccess->Leave();
    }
    return result;
}

U32 DX7Movie::PlayBink(void *parameter)
{
    sMovieCriticalSection->Enter();
    SEMixer *mixer = SEMixer::GetActiveMixer();
    IDirectSound *directSound = mixer != NULL ? mixer->GetDirectSoundInterface() : NULL;
    DX7Movie *movie = ((PlayBinkParameter *)parameter)->mMovie;
    bool isLooping = ((PlayBinkParameter *)parameter)->mIsLooping;
    movie->mThread->SetPriority(0);
    UMSetFloatingPointPrecision(_PC_53);
    if (mixer != NULL && directSound != sDirectSoundInterface) {
        BinkSetSoundSystem(BinkOpenDirectSound, (U32)directSound);
        sDirectSoundInterface = directSound;
    }
    BINK *bink = BinkOpen(movie->mFilename, 0);
    if (bink != NULL) {
        if (movie->CreateFrameBuffer(bink) != keseOK)
            movie->mIsFinished = true;
        movie->mIsPlaying = true;
        movie->mJustStarted = false;
        while (!movie->ShouldStop()) {
            if (UMGetFloatingPointPrecision() != _PC_53)
                UMSetFloatingPointPrecision(_PC_53);
            if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
                UMSetFloatingPointRoundingMode(_RC_NEAR);
            while (BinkWait(bink))
                Sleep(1);
            BinkDoFrame(bink);
            movie->mFrameAccess->Enter();
            if (movie->mFrame->Lock() == keseOK) {
                BinkCopyToBuffer(bink, movie->mFrame->GetMemoryAddress(), movie->mFrame->GetBytesPerRow(),
                                 bink->Height, 0, 0,
                                 BinkDDSurfaceType((IDirectDrawSurface7 *)*(DX7Surface *)movie->mFrame));
                movie->mIsReady = true;
                movie->mFrameReadyEvent->Set();
                movie->mFrame->Unlock();
            }
            movie->mFrameAccess->Leave();
            if (!movie->ShouldStop() && !isLooping)
                movie->mIsFinished = bink->FrameNum == bink->Frames;
            if (!movie->ShouldStop())
                BinkNextFrame(bink);
        }
        movie->mFrameAccess->Enter();
        movie->mIsPlaying = false;
        movie->mFrameReadyEvent->Set();
        if (movie->mFrame != NULL) {
            movie->mFrame->Dereference();
            movie->mFrame = NULL;
        }
        movie->mFrameAccess->Leave();
        BinkClose(bink);
        Sleep(100);
    }
    movie->mJustStarted = false;
    movie->Dereference();
    sMovieCriticalSection->Leave();
    movie->mMovieStopped->Set();                // the movie may be gone by now
    return 0;
}

bool DX7Movie::ShouldStop()
{
    return mIsStopping || mIsFinished;
}

void DX7Movie::Stop()
{
    mIsStopping = true;
    mMovieStopped->Wait(INFINITE);
}
