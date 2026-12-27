// RTSPhysics: the thread that plays the game's ticks, and its random numbers.
// "RTS Engine\Physics\RTSPhysics.cpp". The names of the locks and events are the
// original's, in conditions that ESVerify gets.
#ifndef EE_RTSPHYSICS_H
#define EE_RTSPHYSICS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/ErrorSystem.h"
#include "../lle/TSThread.h"
#include "../lle/URandom.h"
#include "../lle/UString.h"

#include <deque>
#include <vector>

class FSFile;
class NEMessage;
class RTSGraphics;
class TMTimer;
class TSCriticalSection;
class TSEvent;

// What the thread is told, by TSThread::Post. The names are ours.
enum {
    kPhysicsQuit = 0x401,
    kPhysicsStop = 0x402,
    kPhysicsReset = 0x403,                      // stop, and tick as fast as at first
    kPhysicsStart = 0x404
};

const U32 kDoublePrecision = 0x10000;           // _PC_53: what UMSetFloatingPointPrecision takes

class RTSPhysics {
public:
    RTSPhysics(RTSGraphics *graphics, TMTimer *timer, U32 ticksPerSecond, S32 inThreadPriority);
    virtual S32 FUN_0054664b(U32 major, U32 minor, FSFile &file);   // loads it
    virtual void FUN_00546b16(NEMessage *message) = 0;              // queues a message
    virtual S32 FUN_0054744b(U32 major, U32 minor, FSFile &file);   // saves it
    virtual void FUN_005476c1() = 0;                                // the length of a tick is another
    virtual ~RTSPhysics();
    virtual void FUN_00546b0a() = 0;                                // locks the world
    virtual void FUN_00546b26(U32 message, void *first, void *second);  // one of the thread's
    virtual void FUN_00546c3b() = 0;                                // in place of a tick while it's stopped
    virtual void FUN_00546c63() = 0;                                // a tick
    virtual void FUN_00547446() = 0;
    virtual void FUN_00547736() = 0;                                // unlocks the world

    float FUN_005531a8(float least, float most);    // a random number
    float FUN_004446a5();                           // a random number from 0 to 1
    float GetRandomPart() { return mRandom.Generate(); }    // 004446a5, inline (our name)
    float GetRandom(float most) { return (mRandom.Generate() * 2.0f - 1.0f) * most; }    // from -most (our name)
    S32 FUN_005531c2(S32 first, S32 last);          // a random number, both included
    template <class T>
    S32 FUN_004605b6(const std::vector<T> &items)   // a random place in some
    {
        return FUN_005531c2(0, items.size() - 1);
    }
    void FUN_0053a115();                            // kPhysicsQuit, and waits for the thread's end
    void FUN_00553663(float interval);              // how long a tick is, in seconds
    void SetUnknown69(bool value)                   // (our name)
    {
        mUnknown69 = value;
        FUN_00553663(mInterval);
    }

    // (our name) has the thread do something
    S32 Post(U32 message, void *first = NULL, void *second = NULL)
    {
        S32 result = keseOK;

        if (mThread != NULL)
            result = mThread->Post(message, first, second, true);
        return result;
    }

    static U32 Main(void *inThisPointer);

    static UString DAT_00919c08;                    // the thread's data's name

    std::deque<NEMessage *> mServerMessageQueue;    // 4
    URandom mRandom;                                // 18
    U32 mUnknown28;                                 // 28
    volatile bool mIsRunning;                       // 2c
    RTSGraphics *mGraphics;                         // 30
    TSThread *mThread;                              // 34
    TSEvent *mThreadCreated;                        // 38
    TSEvent *mStartThreadMainLoop;                  // 3c
    TSEvent *mThreadDone;                           // 40
    TSEvent *mTimerTick;                            // 44
    TMTimer *mTimer;                                // 48
    TSCriticalSection *mServerMessageQueueLock;     // 4c
    float mInterval;                                // 50 of a tick, in seconds
    U32 mIntervalMilliseconds;                      // 54
    U32 mTicksPerSecond;                            // 58
    U32 mTickCalls;                                 // 5c since it was started
    volatile U32 mTicksToMake;                      // 60 now
    U32 mFirstTicksPerSecond;                       // 64
    volatile bool mIsQuitting;                      // 68
    bool mUnknown69;                                // 69 true
};

ASSERT_SIZE(RTSPhysics, 0x6c);

#endif
