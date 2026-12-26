#include "EEGraphics.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UIManager.h"
#include "../lle/UString.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSMousePointer.h"

#define EE_FILE "C:\\sssi development\\Empire Earth\\Graphics Thread\\EEGraphics.cpp"

// whether the renderer can draw only what changed of the interface
inline bool HasDirtyRectangles()
{
    U32 screen = DAT_00919428;

    return DAT_00919794->GetDirtyRectangleSupport(screen);
}

EEGraphics::EEGraphics(GERasterizer *rasterizer, U32 screen, RTSMouse *mouse, UIManager *uiManager,
                       S32 inThreadPriority)
    : RTSGraphics(rasterizer, screen, mouse, uiManager, rasterizer->GetScreen(screen)->GetIsFullScreen(),
                  inThreadPriority)
{
    mLockMode = kLockWhileBuilding;
    ES_VERIFY_AT(EE_FILE, 73, TSScheduler::CreateEvent(this->mMessageQueueDone) == keseOK);
}

EEGraphics::~EEGraphics()
{
    EERenderObject::FUN_005042fe();
    TSScheduler::DestroyEvent(mMessageQueueDone);
}

void EEGraphics::FUN_0050fdf0()
{
    if (gUIManager != NULL && gUIManager->GetCurrentForm() != NULL
        && (DAT_00919468 || !HasDirtyRectangles()))
        gUIManager->RedrawAll();
    if (mLockMode != kLockWhileBuilding && mLockMode != kLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->WriteLock();
    } else {
        gUIManager->LockUIForCopyData();
        EEWorld::DAT_00918300.mLock->ReadLock();
    }
    DAT_009128ca = false;
    DAT_009128cc = false;
    RTSGraphics::FUN_0050fdf0();
    if (mLockMode == kLockWhileBuilding) {
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
    } else if (mLockMode == kWriteLockWhileBuilding) {
        EEWorld::DAT_00918300.mLock->WriteUnlock();
    }
}

void EEGraphics::FUN_0050ff22(U32 message, void *first, void *second)
{
    switch (message) {
    case kGraphicsUnknown501:
        break;
    case kGraphicsFadeIn:
        EERenderObject::FUN_00504442((U32)first);
        break;
    case kGraphicsFadeOut:
        EERenderObject::FUN_0050448b((U32)first);
        break;
    case kGraphicsShowBars:
        EERenderObject::FUN_0050086f((U32)first);
        break;
    case kGraphicsHideBars:
        EERenderObject::FUN_00500823((U32)first);
        break;
    case kGraphicsMakeLists:
        EERenderObject::FUN_00500379();
        break;
    case kGraphicsFreeLists:
        EERenderObject::FUN_005042fe();
        break;
    case kGraphicsRedrawInterface:
        if (gUIManager != NULL) {
            gUIManager->LockUIForCopyData();
            gUIManager->RedrawAll();
            gUIManager->UnlockUIForCopyData();
        }
        break;
    case kGraphicsScreenshot:
        FUN_004ff00f((EEScreenshot *)first);
        break;
    case kGraphicsSetLockMode:
        mLockMode = (U32)first;
        break;
    case kGraphicsSync:
        mMessageQueueDone->Set();
        break;
    default:
        RTSGraphics::FUN_0050ff22(message, first, second);
        break;
    }
}

S32 EEGraphics::FUN_00510144()
{
    bool wasShown = gMousePointerThread->mIsShown;
    S32 result = RTSGraphics::FUN_00510144();

    if (result == keseOK) {
        gMousePointerThread->mThread->Post(kMousePointerHide, NULL, NULL, true);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        while (gMousePointerThread->mIsShown)
            Sleep(1);
        EEWorld::DAT_00918300.mLock->WriteLock();
        gUIManager->RedrawAll();
        FUN_004ffd64();
        FUN_004ffd64();
        gMouse->FUN_00510c6e();
        gMouse->FUN_00510abc(DAT_00919794->GetScreen(DAT_00919428));
        gMouse->FUN_004ffe39();
        EEWorld::DAT_00918300.mLock->WriteUnlock();
        if (wasShown)
            gMousePointerThread->mThread->Post(kMousePointerShow, NULL, NULL, true);
    }
    return result;
}

void EEGraphics::FUN_0051033c()
{
    RTSGraphics::FUN_0051033c();
}

void EEGraphics::FUN_00510363()
{
    RTSGraphics::FUN_00510363();
}

void EEGraphics::FUN_0051039e()
{
    RTSGraphics::FUN_0051039e();
    if (mLockMode == kLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->ReadUnlock();
        gUIManager->UnlockUIForCopyData();
    } else if (mLockMode == kWriteLockWhileDrawing) {
        EEWorld::DAT_00918300.mLock->WriteUnlock();
    }
}

void EEGraphics::FUN_004ff00f(EEScreenshot *screenshot)
{
    FSFileSpec file;
    UString name;
    UString extension;
    U32 number = 0;
    TMTime time;

    TMGetTimeOfDay(time);
    if (!DAT_00919467 && !screenshot->mIsOfPostGame)
        sprintf(extension, ".%s", "bmp");
    else
        sprintf(extension, ".%s", "jpg");
    do {
        if (screenshot->mIsOfPostGame) {
            sprintf(name, "%u-%u-%u-%.3u", time.mMonth + 1, time.mDay, time.mYear, number);
            file.SetFile(UString("EEPostGame-") + name + extension);
        } else {
            sprintf(name, "%.3u", number);
            file.SetFile(UString("EE") + name + extension);
        }
        ++number;
    } while (file.Create() == kErrorAlreadyDone);
    FUN_004ff1c1(screenshot);
    if (!DAT_00919467 && !screenshot->mIsOfPostGame)
        screenshot->mSurface->Save(file, kImageFileBMP);
    else
        screenshot->mSurface->Save(file, kImageFileJPG);
    screenshot->mDone->Set();
}

void EEGraphics::FUN_004ffd4f()
{
    mThread->Post(kGraphicsMakeLists, NULL, NULL, true);
}

void EEGraphics::FUN_004ffd64()
{
    mThread->Post(kGraphicsRedrawInterface, NULL, NULL, true);
}

void EEGraphics::FUN_004ffd79(EEScreenshot *screenshot)
{
    mThread->Post(kGraphicsScreenshot, screenshot, NULL, true);
}

void EEGraphics::FUN_004ffd92()
{
    mThread->Post(kGraphicsFreeLists, NULL, NULL, true);
}

void EEGraphics::FUN_004ffda7(U32 milliseconds)
{
    mThread->Post(kGraphicsFadeIn, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdc0(U32 milliseconds)
{
    mThread->Post(kGraphicsFadeOut, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdd9(U32 milliseconds)
{
    mThread->Post(kGraphicsShowBars, (void *)milliseconds, NULL, true);
}

void EEGraphics::FUN_004ffdf2(U32 milliseconds)
{
    mThread->Post(kGraphicsHideBars, (void *)milliseconds, NULL, true);
}

S32 EEGraphics::FUN_004ffe0b()
{
    S32 result = mThread->Post(kGraphicsSync, NULL, NULL, true);

    if (result == keseOK)
        mMessageQueueDone->Wait(INFINITE);
    return result;
}
