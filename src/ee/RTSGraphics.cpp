#include "RTSGraphics.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GEMovie.h"
#include "../lle/GERasterizer.h"
#include "../lle/InputSystem.h"
#include "../lle/ISMouse.h"
#include "../lle/SEConductor.h"
#include "../lle/SESoundManager.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "../lle/UIManager.h"
#include "EEMouse.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#include "LobbyWindow.h"
#include "RTSRenderObject.h"
#include "../common/NoItems.h"

// inline calls whose results nobody uses: each brings the limit nearer from which on the compiler calls
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

#define RTS_FILE "C:\\sssi development\\RTS Engine\\Graphics\\RTSGraphics.cpp"

const U32 kSinglePrecision = 0x20000;           // _PC_24: what UMSetFloatingPointPrecision takes

RTSGraphics::RTSGraphics(GERasterizer *rasterizer, U32 screen, RTSMouse *mouse, UIManager *uiManager,
                         bool isFullScreen, S32 inThreadPriority)
{
    ES_VERIFY_AT(RTS_FILE, 72, TSScheduler::CreateEvent(this->mRenderNow, false) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 73, TSScheduler::CreateEvent(this->mThreadCreated) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 74, TSScheduler::CreateEvent(this->mThreadDone) == keseOK);
    mRasterizer = rasterizer;
    mSurface = rasterizer->GetSecondarySurface(screen);
    mMouse = mouse;
    mUIManager = uiManager;
    mMovieControl = NULL;
    mScreen = screen;
    mMovie = NULL;
    mUnknown50 = 0;
    mUnknown54 = false;
    mIsMovieShown = false;
    mIsPaused = true;
    mIsQuitting = false;
    mIsPausing = false;
    mIsResuming = false;
    mIsWindowed = !isFullScreen;
    mUnknown5b = false;
    mClears = false;
    GESurface *surface = mSurface;
    while (surface != NULL) {
        mScreenSurface = surface;
        if (surface->GetAttachedSurfaceCount() == 0)
            break;
        if (mScreenSurface->GetAttachedSurface(0)->GetType() == kSurfaceDepth)
            break;
        surface = surface->GetAttachedSurface(0);
    }
    ES_VERIFY_AT(RTS_FILE, 111, TSScheduler::CreateThread(this->mThread, RTSGraphics::Main, (void*)this) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 112, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_00913a98);
}

RTSGraphics::~RTSGraphics()
{
    if (mMovie != NULL) {
        mMovie->Dereference();
        mMovie = NULL;
    }
    TSScheduler::DestroyEvent(mRenderNow);
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyThread(mThread);
}

void RTSGraphics::FUN_0050fdf0()
{
    for (U32 i = 0; i < mRenderObjects.size(); ++i)
        mRenderObjects[i]->FUN_00506fb9();
}

U32 RTSGraphics::Main(void *inThisPointer)
{
    RTSGraphics *graphics = (RTSGraphics *)inThisPointer;
    U32 message;
    void *first;
    void *second;
    S32 result;

    graphics->mThreadCreated->Set();
    UMSetFloatingPointPrecision(kSinglePrecision);
    while (!graphics->mIsQuitting) {
        result = graphics->mThread->Receive(message, first, second);
        if (UMGetFloatingPointPrecision() != kSinglePrecision)
            UMSetFloatingPointPrecision(kSinglePrecision);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        if (result == keseOK)
            graphics->FUN_0050ff22(message, first, second);
        if (!FUN_0067e7cc() && !graphics->mIsPaused && !graphics->mIsQuitting) {
            gMouse->mInputLock->Enter();
            gISMouse->RefreshXY();
            gMouse->FUN_00510e5d();
            gMouse->mInputLock->Leave();
            graphics->FUN_0051015d(true, true);
        }
        Sleep(1);
    }
    graphics->mThreadDone->Set();
    return 0;
}

void RTSGraphics::FUN_0050ff0a()
{
    mRenderObjects.pop_back();
}

void RTSGraphics::FUN_0050ff12(RTSRenderObject *object)
{
    mRenderObjects.push_back(object);
}

void RTSGraphics::FUN_0050ff22(U32 message, void *first, void *second)
{
    switch (message) {
    case kGraphicsQuit:
        mIsQuitting = true;
        break;
    case kGraphicsWaitForVSync:
        mRasterizer->SetWaitForVSync(*(bool *)&first, mScreen);
        break;
    case kGraphicsPause:
        mIsPausing = false;
        mIsPaused = true;
        break;
    case kGraphicsResume:
        mIsResuming = false;
        mIsPaused = false;
        break;
    case kGraphicsAddRenderObject:
        FUN_0050ff12((RTSRenderObject *)first);
        break;
    case kGraphicsRemoveRenderObject:
        FUN_0050ff0a();
        break;
    case kGraphicsClearRenderObjects:
        mRenderObjects.clear();
        break;
    case kGraphicsSetRasterizer:
        mRasterizer = (GERasterizer *)first;
        mScreen = (U32)second;
        break;
    case kGraphicsSetUIManager:
        mUIManager = (UIManager *)first;
        break;
    case kGraphicsSetUnknown54:
        mUnknown54 = *(bool *)&first;
        if (!mUnknown54 && mUIManager != NULL && mUIManager->GetCurrentForm() != NULL)
            mUIManager->RedrawAll();
        break;
    case kGraphicsPlayMovie: {
        FSFileSpec *file = (FSFileSpec *)first;

        mMovie = mRasterizer->CreateMovie(*file, mScreen);
        mMusicVolume = DAT_00919844->GetVolume();
        mSoundVolume = gSoundManager->GetMasterVolume();
        DAT_00919844->SetVolume(0.0f);
        gSoundManager->SetMasterVolume(0.0f);
        delete file;
        break;
    }
    case kGraphicsEndMovie:
        if (mMovie != NULL) {
            mMovie->Stop();
            while (mMovie->GetIsPlaying())
                Sleep(1);
            mIsMovieShown = false;
            mMovie->Dereference();
            mMovie = NULL;
        }
        gUserInterfaceThread->FUN_00661d61(mMovieControl);
        if (mMovieControl != NULL)
            mMovieControl->Dereference();
        DAT_00919844->SetVolume(mMusicVolume);
        gSoundManager->SetMasterVolume(mSoundVolume);
        break;
    case kGraphicsSetUnknown5b:
        mUnknown5b = *(bool *)&first;
        break;
    case kGraphicsShowOverdraw: {
        bool shows = *(bool *)&first;

        mRasterizer->SetDisplayOverdrawMode(shows, mScreen);
        mClears = shows;
        break;
    }
    case kGraphicsShowNoTextures:
        mRasterizer->SetDisplayNoTextureMode(*(bool *)&first, mScreen);
        break;
    }
}

S32 RTSGraphics::FUN_00510144()
{
    return mRasterizer->GetScreen(mScreen)->RestoreAllSurfaces();
}

void RTSGraphics::FUN_0051015d(bool drawsMouse, bool showsScene)
{
    S32 result;
    GE2DPoint origin;

    SPEND4(kNoItems), SPEND4(kNoItems), SPEND4(kNoItems), SPEND4(kNoItems);
    if (mMovie != NULL && ((mMovie->GetIsReady() && mMovie->GetIsPlaying()) || mMovie->GetJustStarted())) {
        mIsMovieShown = true;
        result = mMovie->RenderFrame();
    } else {
        if (mMovie != NULL && !mMovie->GetIsPlaying()) {
            mMovie->Dereference();
            mMovie = NULL;
            mIsMovieShown = false;
            gUserInterfaceThread->FUN_00661d61(mMovieControl);
            if (mMovieControl != NULL)
                mMovieControl->Dereference();
            DAT_00919844->SetVolume(mMusicVolume);
            gSoundManager->SetMasterVolume(mSoundVolume);
        }
        FUN_0050fdf0();
        FUN_0051033c();
        if (mClears)
            mRasterizer->Clear(GEColor(0.0f, 0.0f, 0.0f), mRasterizer->GetViewport(mScreen).GetViewRectangle(),
                               mScreen);
        FUN_0067e811();
        if (!FUN_0067e7cc()) {
            result = mRasterizer->BeginScene(mSurface, mScreen);
            if (result == keseOK) {
                FUN_00510363();
                result = mRasterizer->EndScene(mScreen);
            }
        } else {
            result = 5;
        }
        FUN_0067e81d();
        FUN_0051039e();
        mSurface->TextUnlock();
    }
    if (result == keseOK) {
        if (drawsMouse) {
            mMouse->FUN_00510c6e();
            mMouse->FUN_0051078a(mSurface, origin);
            mMouse->FUN_00510bc2(mSurface, origin);
        }
        if (showsScene) {
            FUN_0067e811();
            if (!FUN_0067e7cc())
                mRasterizer->ShowScene(mScreen);
            FUN_0067e81d();
        }
        if (drawsMouse) {
            mMouse->FUN_005108ee(mScreenSurface, origin, mIsWindowed);
            mMouse->FUN_004ffe39();
        }
    } else if (result == 9) {
        FUN_00510144();
    }
}

void RTSGraphics::FUN_0051033c()
{
    for (U32 i = 0; i < mRenderObjects.size(); ++i)
        mRenderObjects[i]->FUN_005067d4();
}

void RTSGraphics::FUN_00510363()
{
    mRasterizer->SetAlphaTestingRefValue(0.0f, mScreen);
    for (U32 i = 0; i < mRenderObjects.size(); ++i)
        mRenderObjects[i]->FUN_00508390();
}

void RTSGraphics::FUN_0051039e()
{
    for (U32 i = 0; i < mRenderObjects.size(); ++i)
        mRenderObjects[i]->FUN_0050dc3a();
}

void RTSGraphics::FUN_005103c5()
{
    mThread->Post(kGraphicsClearRenderObjects, NULL, NULL, true);
}

void RTSGraphics::FUN_005103da()
{
    mThread->Post(kGraphicsQuit, NULL, NULL, true);
    mThreadDone->Wait(INFINITE);
}

S32 RTSGraphics::FUN_005103fe()
{
    while (mIsResuming)
        Sleep(1);
    mIsPausing = true;
    return mThread->Post(kGraphicsPause, NULL, NULL, true);
}

S32 RTSGraphics::FUN_0051042b(const FSFileSpec &movie, UReferenceCounter *control)
{
    FSFileSpec *file = new FSFileSpec(movie);

    if (control != NULL)
        control->Reference();
    mMovieControl = control;
    return mThread->Post(kGraphicsPlayMovie, file, NULL, true);
}

void RTSGraphics::FUN_00510479(RTSRenderObject *object)
{
    mThread->Post(kGraphicsAddRenderObject, object, NULL, true);
}

void RTSGraphics::FUN_00510492(bool value)
{
    mThread->Post(kGraphicsSetUnknown5b, (void *)value, NULL, true);
}

void RTSGraphics::FUN_005104ad(GERasterizer *rasterizer, U32 screen)
{
    mThread->Post(kGraphicsSetRasterizer, rasterizer, (void *)screen, true);
}

void RTSGraphics::FUN_005104c8(bool value)
{
    mThread->Post(kGraphicsSetUnknown54, (void *)value, NULL, true);
}

void RTSGraphics::FUN_005104e3()
{
    while (mIsPausing)
        Sleep(1);
    mIsResuming = true;
    mThread->Post(kGraphicsResume, NULL, NULL, true);
}

void RTSGraphics::FUN_00510510()
{
    mThread->Post(kGraphicsEndMovie, NULL, NULL, true);
}

void RTSGraphics::FUN_00510525(GESurface *surface)
{
    GESurface *next = surface;

    mSurface = surface;
    while (next != NULL) {
        mScreenSurface = next;
        if (next->GetAttachedSurfaceCount() == 0)
            break;
        if (mScreenSurface->GetAttachedSurface(0)->GetType() == kSurfaceDepth)
            break;
        next = next->GetAttachedSurface(0);
    }
}
