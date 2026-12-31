#include "RTSPhysics.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/NEMessage.h"
#include "../lle/NESynchronousCommunications.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "EEPhysics.h"
#include "EmpireEarth.h"
#include "RTSGraphics.h"

#define RTS_FILE "C:\\sssi development\\RTS Engine\\Physics\\RTSPhysics.cpp"

static UString DAT_00919c08("RTSPhysics Data");    // the thread's data's name

RTSPhysics::RTSPhysics(RTSGraphics *graphics, TMTimer *timer, U32 ticksPerSecond, S32 inThreadPriority)
{
    ES_VERIFY_AT(RTS_FILE, 49, TSScheduler::CreateEvent(this->mThreadCreated) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 50, TSScheduler::CreateEvent(this->mThreadDone) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 51, TSScheduler::CreateEvent(this->mStartThreadMainLoop) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 52, TSScheduler::CreateEvent(this->mTimerTick,false) == keseOK);
    mGraphics = graphics;
    mInterval = 1.0f;
    mFirstTicksPerSecond = ticksPerSecond;
    mTicksPerSecond = 1;
    mIntervalMilliseconds = 1000;
    mTickCalls = 0;
    mTicksToMake = 0;
    mUnknown28 = 0;
    mIsRunning = false;
    mIsQuitting = false;
    mRandom.SetSeed(1);
    mTimer = timer;
    mTimer->Stop();
    mTimer->SetTimerType(1);
    mTimer->SetEvent(mTimerTick);
    mTimer->SetInterval(mIntervalMilliseconds, kTimeMilliseconds);
    mUnknown69 = true;
    ES_VERIFY_AT(RTS_FILE, 81, TSScheduler::CreateThread(this->mThread, RTSPhysics::Main, (void*)this) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 82, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_00913aa8);
    ES_VERIFY_AT(RTS_FILE, 91, TSScheduler::CreateCriticalSection(this->mServerMessageQueueLock) == keseOK);
}

RTSPhysics::~RTSPhysics()
{
    mTimer->Stop();
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyEvent(mStartThreadMainLoop);
    TSScheduler::DestroyEvent(mTimerTick);
    TSScheduler::DestroyThread(mThread);
    mServerMessageQueueLock->Enter();
    while (mServerMessageQueue.size() > 0) {
        NEMessage *message = mServerMessageQueue.front();
        mServerMessageQueue.pop_front();
        message->Dereference();
    }
    mServerMessageQueueLock->Leave();
    TSScheduler::DestroyCriticalSection(mServerMessageQueueLock);
}

KEPT RTSPhysics::FUN_005531a8(float least, float most)
{
    return mRandom.Generate(least, most);
}

S32 RTSPhysics::FUN_005531c2(S32 first, S32 last)
{
    S32 end = last + 1;
    S32 result = URound(mRandom.Generate() * (end - first) + first);

    if (result == end)
        result = last;
    return result;
}

S32 RTSPhysics::FUN_0054664b(U32 major, U32 minor, FSFile &file)
{
    U32 seed;
    bool isRunning;
    bool isQuitting;
    S32 result;

    result = file.Read(seed);
    if (result == keseOK) {
        mRandom.SetSeed(seed);
        result = file.Read(mUnknown28);
        if (result == keseOK) {
            result = file.Read(isRunning);
            if (result == keseOK) {
                result = file.Read(mInterval);
                if (result == keseOK) {
                    result = file.Read(mIntervalMilliseconds);
                    if (result == keseOK) {
                        result = file.Read(mTicksPerSecond);
                        if (result == keseOK) {
                            result = file.Read(mTickCalls);
                            if (result == keseOK) {
                                result = file.Read(mFirstTicksPerSecond);
                                if (result == keseOK) {
                                    result = file.Read(isQuitting);
                                    if (result == keseOK) {
                                        mIsQuitting = isQuitting;
                                        result = file.Read(mUnknown69);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    mTicksToMake = 0;
    mTimer->Stop();
    mTimer->SetInterval(mIntervalMilliseconds, kTimeMilliseconds);
    if (mIsRunning)
        result = mTimer->Start();
    return result;
}

U32 RTSPhysics::Main(void *inThisPointer)
{
    RTSPhysics *physics = (RTSPhysics *)inThisPointer;
    U32 last = 0;
    U32 message;
    void *first;
    void *second;
    S32 result;
    U32 passed;

    physics->mThreadCreated->Set();
    physics->mStartThreadMainLoop->Wait(INFINITE);
    UMSetFloatingPointPrecision(kDoublePrecision);
    while (!physics->mIsQuitting) {
        result = physics->mThread->Receive(message, first, second);
        if (UMGetFloatingPointPrecision() != kDoublePrecision)
            UMSetFloatingPointPrecision(kDoublePrecision);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        if (result == keseOK)
            physics->FUN_00546b26(message, first, second);
        if (physics->mIsRunning && !physics->mIsQuitting) {
            passed = (TMGetTime() - last) / physics->mIntervalMilliseconds;
            if (passed > 1)
                physics->mTicksToMake += passed - 1;
            do {
                result = physics->mTimerTick->Wait(3000);
                last = TMGetTime();
                if (result == kErrorTimeout) {
                    physics->mTimer->Stop();
                    physics->mTimer->SetInterval(physics->mIntervalMilliseconds, kTimeMilliseconds);
                    result = physics->mTimer->Start();
                    ESDebugOut("!RTSPhysics::Main: the timer wasn't ticking. Performed a hard reset on the timer.\n");
                }
            } while (result == kErrorTimeout);
            physics->FUN_00546b0a();
            physics->mTicksToMake++;
            EEPhysics *eePhysics = dynamic_cast<EEPhysics *>(physics);
            bool isBehind = DAT_0091984c->GetNumberOfCTsProcessedInPhysics() + 1
                            < DAT_0091984c->GetCurrentCommunicationsTick();
            if (isBehind != false) {
                physics->mTicksToMake = 100000;
            } else if (eePhysics != NULL && eePhysics->mTicksLeft < physics->mTicksToMake) {
                physics->mTicksToMake = eePhysics->mTicksLeft;
                if (physics->mTicksToMake == 0)
                    physics->mTicksToMake = 1;
            }
            if (physics->mTicksToMake > 0 && physics->mIsRunning) {
                physics->FUN_00546c63();
                physics->mTickCalls++;
                physics->mTicksToMake--;
                if (physics->mTicksToMake > 0 && physics->mIsRunning) {
                    physics->FUN_00546c63();
                    physics->mTickCalls++;
                    physics->mTicksToMake--;
                }
            }
            physics->mGraphics->mRenderNow->Set();
            physics->FUN_00547736();
        } else {
            physics->FUN_00546c3b();
            physics->mGraphics->mRenderNow->Set();
            Sleep(1);
        }
    }
    physics->mThreadDone->Set();
#ifndef PORT                    // by now it may be gone
    physics->mTicksToMake;
#endif
    return 0;
}

void RTSPhysics::FUN_00546b26(U32 message, void *, void *)
{
    switch (message) {
    case kPhysicsQuit:
        mIsQuitting = true;
        break;
    case kPhysicsStop:
        mIsRunning = false;
        mTimer->Stop();
        mTimerTick->Clear();
        mTickCalls = 0;
        mTicksToMake = 0;
        break;
    case kPhysicsReset:
        mIsRunning = false;
        mTimer->Stop();
        mTimerTick->Clear();
        FUN_00553663(1.0f / mFirstTicksPerSecond);
        mTickCalls = 0;
        mTicksToMake = 0;
        break;
    case kPhysicsStart:
        mTickCalls = 0;
        mTicksToMake = 0;
        mTimerTick->Clear();
        mTimer->Start();
        mIsRunning = true;
        break;
    }
}

S32 RTSPhysics::FUN_0054744b(U32 major, U32 minor, FSFile &file)
{
    bool isRunning = mIsRunning;
    bool isQuitting = mIsQuitting;
    S32 result;

    result = file.Write(mRandom.GetSeed());
    if (result == keseOK) {
        result = file.Write(mUnknown28);
        if (result == keseOK) {
            result = file.Write(isRunning);
            if (result == keseOK) {
                result = file.Write(mInterval);
                if (result == keseOK) {
                    result = file.Write(mIntervalMilliseconds);
                    if (result == keseOK) {
                        result = file.Write(mTicksPerSecond);
                        if (result == keseOK) {
                            result = file.Write(mTickCalls);
                            if (result == keseOK) {
                                result = file.Write(mFirstTicksPerSecond);
                                if (result == keseOK) {
                                    result = file.Write(isQuitting);
                                    if (result == keseOK)
                                        result = file.Write(mUnknown69);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

void RTSPhysics::FUN_00553663(float interval)
{
    if (interval != mInterval) {
        mInterval = interval;
        mIntervalMilliseconds = UMFloorUnsigned(interval * 1000.0f);
        mTicksPerSecond = UMFloorUnsigned(1.0f / interval);
        mTimer->Stop();
        mTimer->SetInterval(mIntervalMilliseconds, kTimeMilliseconds);
        if (mIsRunning)
            mTimer->Start();
    }
    FUN_005476c1();
}

KEPT RTSPhysics::FUN_004446a5()
{
    return mRandom.Generate();
}
