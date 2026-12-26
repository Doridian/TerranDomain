#include "RTSMousePointer.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEScreen.h"
#include "../lle/GESurface.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISMouse.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "EEMouse.h"
#include "EmpireEarth.h"

#define RTS_FILE "C:\\sssi development\\RTS Engine\\Graphics\\RTSMousePointer.cpp"

const U32 kDoublePrecision = 0x10000;           // _PC_53: what UMSetFloatingPointPrecision takes

RTSMousePointer::RTSMousePointer(RTSMouse *mouse, GEWindow *window, S32 inThreadPriority)
    : mWindow(window)
{
    ES_VERIFY_AT(RTS_FILE, 44, TSScheduler::CreateEvent(this->mThreadCreated) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 45, TSScheduler::CreateEvent(this->mThreadDone) == keseOK);
    mSurface = NULL;
    mMouse = mouse;
    mIsShown = false;
    mIsQuitting = false;
    ES_VERIFY_AT(RTS_FILE, 54, TSScheduler::CreateThread(this->mThread, RTSMousePointer::Main, (void*)this) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 55, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_00913a78);
}

RTSMousePointer::~RTSMousePointer()
{
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyThread(mThread);
}

U32 RTSMousePointer::Main(void *inThisPointer)
{
    RTSMousePointer *pointer = (RTSMousePointer *)inThisPointer;
    GE2DPoint last(-1.0f, -1.0f);
    GE2DPoint origin;
    U32 message;
    void *first;
    void *second;
    S32 result;

    pointer->mThreadCreated->Set();
    UMSetFloatingPointPrecision(kDoublePrecision);
    while (!pointer->mIsQuitting) {
        result = pointer->mThread->Receive(message, first, second);
        if (UMGetFloatingPointPrecision() != kDoublePrecision)
            UMSetFloatingPointPrecision(kDoublePrecision);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        if (result == keseOK)
            pointer->FUN_005112a4(message, first, second);
        if (pointer->mIsShown && !pointer->mIsQuitting && pointer->mSurface != NULL) {
            gMouse->mInputLock->Enter();
            gISMouse->RefreshXY();
            gMouse->FUN_00510e5d();
            gMouse->mInputLock->Leave();
            GE2DPoint position = pointer->mMouse->mPosition;
            if (position != last) {
                pointer->mMouse->FUN_00510c6e();
                last = position;
                if (pointer->mSurface->GetParentScreen()->GetIsFullScreen())
                    origin = GE2DPoint(0.0f, 0.0f);
                else
                    origin = pointer->mWindow->GetClientOrigin();
                pointer->mMouse->FUN_005108ee(pointer->mSurface, origin, false);
                pointer->mMouse->FUN_0051078a(pointer->mSurface, origin);
                pointer->mMouse->FUN_00510bc2(pointer->mSurface, origin);
                pointer->mMouse->FUN_004ffe39();
            }
        }
        Sleep(25);
    }
    pointer->mThreadDone->Set();
    return 0;
}

void RTSMousePointer::FUN_005112a4(U32 message, void *first, void *)
{
    switch (message) {
    case kMousePointerQuit:
        mIsQuitting = true;
        break;
    case kMousePointerHide:
        mIsShown = false;
        break;
    case kMousePointerShow:
        mIsShown = true;
        break;
    case kMousePointerSetSurface:
        mSurface = (GESurface *)first;
        break;
    }
}
