// The time, and timers that call or signal (TMTimer) or are asked (TMPoll);
// from lle's exports.
#ifndef LLE_TMTIMER_H
#define LLE_TMTIMER_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

class TSEvent;

struct TMTime {
    U32 mMonth;                 // from 0
    U32 mDay;
    U32 mYear;
    U32 mHour;
    U32 mMinute;
    U32 mSecond;
};

// What a time is given in. The names are ours.
enum {
    kTimeMilliseconds = 0,
    kTimeMicroseconds = 1
};

LLE_API S32 TMInitialize();
LLE_API U32 TMGetTime();        // in milliseconds
LLE_API __int64 TMGetMicroTime();
LLE_API void TMGetTimeOfDay(TMTime &time);

class LLE_API TMPoll {
public:
    TMPoll(U32 interval, U32 units = kTimeMilliseconds, bool isRunning = true);
    ~TMPoll() {}

    bool GetIsPaused() const { return mIsRunning && mElapsed > 0; }
    bool GetIsRunning() const { return mIsRunning; }
    U32 GetTimeLeft() const;
    void Pause();
    U32 Poll();                 // how often the interval has passed
    void Resume();
    void SetTimeDelay(U32 interval) { mInterval = interval > 0 ? interval : 1; }
    void Start();
    void Stop() { mIsRunning = false; }

private:
    static __int64 sCounterFrequency;   // counts per unit

    __int64 mStart;
    __int64 mElapsed;           // when it was paused, 0 when it isn't
    U32 mUnits;
    U32 mInterval;
    bool mIsCounter;            // or else timeGetTime
    bool mIsRunning;
};

class LLE_API TMTimer {
public:
    TMTimer(U32 interval, U32 units = kTimeMilliseconds, bool isRepeating = true);
    ~TMTimer();

    // these fail while it runs
    S32 SetCallback(void (*callback)(void *), void *argument);
    S32 SetEvent(TSEvent *event);
    S32 SetInterval(U32 interval, U32 units);
    S32 SetRepeating(bool isRepeating);
    S32 SetTimerType(U32 type);

    S32 Start();
    S32 Stop();
    S32 Stop(U32 &milliseconds, U32 &remainder);

private:
    static void __stdcall TimerCallback(unsigned int id, unsigned int message, unsigned long timer,
                                        unsigned long first, unsigned long second);

    void (*mCallback)(void *);
    void *mArgument;
    TSEvent *mEvent;
    U32 mType;                  // 0 calls, others set the event
    U32 mUnits;                 // always 0: the interval is converted
    U32 mInterval;
    U32 mStart;
    U32 mID;
    bool mIsRepeating;
    bool mIsRunning;
};

ASSERT_SIZE(TMPoll, 0x20);
ASSERT_SIZE(TMTimer, 0x24);

#endif
