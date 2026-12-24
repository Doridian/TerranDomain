#include "TMTimer.h"

#include "ErrorSystem.h"
#include "TSLocks.h"
#include "UShutdown.h"

#include <mmsystem.h>

// GOG's build is patched to use timeGetTime always: a jump and a cleared
// register, in the constructor of TMPoll and in TMInitialize. (There the
// interval isn't converted from microseconds.)
static const bool kUsesCounter = false;

static __int64 sCountsPerMillisecond;
static float sCountsPerMicrosecond;
static bool sIsInitialized;
static bool sHasCounter;

__int64 TMPoll::sCounterFrequency;

U32 TMGetTime()
{
    if (sHasCounter) {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        return (U32)(counter.QuadPart / sCountsPerMillisecond);
    }
    return timeGetTime();
}

__int64 TMGetMicroTime()
{
    if (sHasCounter) {
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        return (__int64)(counter.QuadPart / sCountsPerMicrosecond);
    }
    return timeGetTime();
}

void TMGetTimeOfDay(TMTime &time)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    time.mSecond = now.wSecond;
    time.mMinute = now.wMinute;
    time.mHour = now.wHour;
    time.mDay = now.wDay;
    time.mMonth = now.wMonth - 1;
    time.mYear = now.wYear;
}

static void TMShutdown(bool)
{
    timeEndPeriod(1);
}

S32 TMInitialize()
{
    LARGE_INTEGER frequency;
    timeBeginPeriod(1);
    sIsInitialized = true;
    sHasCounter = QueryPerformanceFrequency(&frequency) == TRUE && kUsesCounter;
    if (sHasCounter) {
        sCountsPerMillisecond = frequency.QuadPart / 1000;
        sCountsPerMicrosecond = frequency.QuadPart * 1e-6f;
    }
    return URegisterShutdown(TMShutdown);
}

TMPoll::TMPoll(U32 interval, U32 units, bool isRunning)
{
    LARGE_INTEGER frequency;
    S32 unitsPerSecond = units != kTimeMilliseconds ? 1000000 : 1000;
    if (QueryPerformanceFrequency(&frequency) && kUsesCounter) {
        mIsCounter = true;
        sCounterFrequency = frequency.QuadPart / unitsPerSecond;
        QueryPerformanceCounter((LARGE_INTEGER *)&mStart);
    } else {
        sCounterFrequency = 1;
        mStart = timeGetTime();
        mIsCounter = false;
    }
    mElapsed = 0;
    mUnits = units;
    mIsRunning = false;
    mInterval = interval;
    if (isRunning)
        Start();
}

U32 TMPoll::GetTimeLeft() const
{
    U32 result = 0;
    U32 scale = 1;
    if (mIsRunning) {
        __int64 now;
        if (mIsCounter) {
            QueryPerformanceCounter((LARGE_INTEGER *)&now);
        } else {
            now = timeGetTime();
            if (mUnits == kTimeMicroseconds)
                scale = 1000;
        }
        __int64 elapsed = (now - mStart) / sCounterFrequency;
        if (elapsed < mInterval)
            result = mInterval - (U32)elapsed;
    }
    return result * scale;
}

void TMPoll::Pause()
{
    ((LARGE_INTEGER *)&mElapsed)->HighPart = 0;
    ((LARGE_INTEGER *)&mElapsed)->LowPart = mInterval - GetTimeLeft();
}

U32 TMPoll::Poll()
{
    U32 result = 0;
    U32 scale = 1;
    if (mIsRunning && mElapsed == 0) {
        __int64 now;
        if (mIsCounter) {
            QueryPerformanceCounter((LARGE_INTEGER *)&now);
        } else {
            now = timeGetTime();
            if (mUnits == kTimeMicroseconds)
                scale = 1000;
        }
        __int64 elapsed = (now - mStart) / sCounterFrequency;
        result = (U32)(elapsed / mInterval);
        if (result != 0) {
            U32 rest = (U32)elapsed - result * mInterval;
            mStart += (elapsed - rest) * sCounterFrequency;
        }
    }
    return result * scale;
}

void TMPoll::Resume()
{
    if (mElapsed > 0 && mIsRunning) {
        if (mIsCounter) {
            QueryPerformanceCounter((LARGE_INTEGER *)&mStart);
            mStart += mElapsed;
        } else {
            mStart = timeGetTime() + mElapsed;
        }
        mElapsed = 0;
    }
}

void TMPoll::Start()
{
    if (!mIsRunning) {
        mIsRunning = true;
        mElapsed = 0;
        if (mIsCounter)
            QueryPerformanceCounter((LARGE_INTEGER *)&mStart);
        else
            mStart = timeGetTime();
    }
}

TMTimer::TMTimer(U32 interval, U32 units, bool isRepeating)
{
    mInterval = interval / (units != kTimeMilliseconds ? 1000 : 1);
    mIsRepeating = isRepeating;
    mUnits = 0;
    mIsRunning = false;
    mCallback = 0;
    mArgument = 0;
    mEvent = 0;
    mType = 0;
    mID = 0;
    mStart = 0;
}

TMTimer::~TMTimer()
{
    Stop();
}

S32 TMTimer::SetCallback(void (*callback)(void *), void *argument)
{
    S32 result = keseOK;
    if (!mIsRunning) {
        mCallback = callback;
        mArgument = argument;
    } else {
        result = kErrorRunning;
    }
    return result;
}

S32 TMTimer::SetEvent(TSEvent *event)
{
    S32 result = keseOK;
    if (!mIsRunning)
        mEvent = event;
    else
        result = kErrorRunning;
    return result;
}

S32 TMTimer::SetInterval(U32 interval, U32 units)
{
    S32 result;
    if (!mIsRunning) {
        mInterval = interval / (units != kTimeMilliseconds ? 1000 : 1);
        mUnits = 0;
        result = keseOK;
    } else {
        result = kErrorRunning;
    }
    return result;
}

S32 TMTimer::SetRepeating(bool isRepeating)
{
    S32 result = keseOK;
    if (!mIsRunning)
        mIsRepeating = isRepeating;
    else
        result = kErrorRunning;
    return result;
}

S32 TMTimer::SetTimerType(U32 type)
{
    S32 result = keseOK;
    if (!mIsRunning)
        mType = type;
    else
        result = kErrorRunning;
    return result;
}

S32 TMTimer::Start()
{
    S32 result;
    LPTIMECALLBACK callback;
    DWORD user = 0;
    U32 flags;
    if (!mIsRunning) {
        mStart = timeGetTime();
        if (mType == 0) {
            callback = TimerCallback;
            user = (DWORD)this;
            flags = TIME_ONESHOT | TIME_CALLBACK_FUNCTION;
        } else {
            callback = (LPTIMECALLBACK)(void *)*mEvent;
            flags = TIME_ONESHOT | TIME_CALLBACK_EVENT_SET;
        }
        if (mIsRepeating)
            flags |= TIME_PERIODIC;
        mID = timeSetEvent(mInterval, 0, callback, user, flags);
        if (mID != 0) {
            mIsRunning = true;
            result = keseOK;
        } else {
            result = kErrorNotFound;
        }
    } else {
        result = kErrorRunning;
    }
    return result;
}

S32 TMTimer::Stop()
{
    if (mIsRunning && timeKillEvent(mID) == TIMERR_NOERROR) {
        mIsRunning = false;
        return keseOK;
    }
    return kErrorNotFound;
}

S32 TMTimer::Stop(U32 &milliseconds, U32 &remainder)
{
    S32 result;
    if (mIsRunning) {
        U32 now = timeGetTime();
        if (timeKillEvent(mID) == TIMERR_NOERROR) {
            milliseconds = now - mStart;
            remainder = 0;
            mIsRunning = false;
            result = keseOK;
        } else {
            result = kErrorNotFound;
        }
    } else {
        result = kErrorNotFound;
    }
    return result;
}

void __stdcall TMTimer::TimerCallback(unsigned int, unsigned int, unsigned long timer, unsigned long, unsigned long)
{
    TMTimer *self = (TMTimer *)timer;
    if (self->mIsRepeating)
        self->mStart = timeGetTime();
    else
        self->mIsRunning = false;
    if (self->mCallback != 0)
        self->mCallback(self->mArgument);
}
