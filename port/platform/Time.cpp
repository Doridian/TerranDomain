// Windows' clocks and timers over std::chrono.
// first: they aren't meant for windows.h's min and max
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

#include "Platform.h"

#include <mmsystem.h>

typedef std::chrono::steady_clock Clock;

static const Clock::time_point gStart = Clock::now();

DWORD timeGetTime()
{
    // never near 0, as src/ has 0 for "not yet"
    return (DWORD)(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - gStart).count() + 100000);
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency)
{
    frequency->QuadPart = 1000000000;
    return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *counter)
{
    counter->QuadPart = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - gStart).count();
    return TRUE;
}

MMRESULT timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
MMRESULT timeEndPeriod(UINT) { return TIMERR_NOERROR; }

void Sleep(DWORD milliseconds)
{
    if (milliseconds == 0)
        std::this_thread::yield();
    else
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

void GetLocalTime(SYSTEMTIME *out)
{
    std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    time_t seconds = std::chrono::system_clock::to_time_t(now);
    struct tm parts;
    localtime_r(&seconds, &parts);
    out->wYear = (WORD)(parts.tm_year + 1900);
    out->wMonth = (WORD)(parts.tm_mon + 1);
    out->wDayOfWeek = (WORD)parts.tm_wday;
    out->wDay = (WORD)parts.tm_mday;
    out->wHour = (WORD)parts.tm_hour;
    out->wMinute = (WORD)parts.tm_min;
    out->wSecond = (WORD)parts.tm_sec;
    out->wMilliseconds =
        (WORD)(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
}

// --- timers: one thread calls them all, as Windows' does

struct Timer {
    Clock::time_point mNext;
    UINT mPeriod;               // 0: once
    LPTIMECALLBACK mCallback;
    uintptr_t mWhat;
    bool mIsEvent;
};

// never destroyed, as the thread runs until the program ends
static std::mutex &gLock = *new std::mutex;
static std::condition_variable &gChanged = *new std::condition_variable;
static std::map<UINT, Timer> &gTimers = *new std::map<UINT, Timer>;
static UINT gLastID;
static bool gIsRunning;

static void RunTimers()
{
    std::unique_lock<std::mutex> lock(gLock);
    for (;;) {
        std::map<UINT, Timer>::iterator first = gTimers.end();
        for (std::map<UINT, Timer>::iterator at = gTimers.begin(); at != gTimers.end(); ++at) {
            if (first == gTimers.end() || at->second.mNext < first->second.mNext)
                first = at;
        }
        if (first == gTimers.end()) {
            gChanged.wait(lock);
        } else if (Clock::now() < first->second.mNext) {
            Clock::time_point next = first->second.mNext;
            gChanged.wait_until(lock, next);
        } else {
            UINT id = first->first;
            Timer timer = first->second;
            if (timer.mPeriod != 0)
                first->second.mNext += std::chrono::milliseconds(timer.mPeriod);
            else
                gTimers.erase(first);
            lock.unlock();
            if (timer.mIsEvent)
                SetEvent((HANDLE)timer.mCallback);
            else
                timer.mCallback(id, 0, timer.mWhat, 0, 0);
            lock.lock();
        }
    }
}

MMRESULT timeSetEvent(UINT milliseconds, UINT, LPTIMECALLBACK callback, uintptr_t what, UINT how)
{
    std::lock_guard<std::mutex> lock(gLock);
    Timer timer;
    timer.mNext = Clock::now() + std::chrono::milliseconds(milliseconds);
    timer.mPeriod = how & TIME_PERIODIC ? (milliseconds != 0 ? milliseconds : 1) : 0;
    timer.mCallback = callback;
    timer.mWhat = what;
    timer.mIsEvent = (how & TIME_CALLBACK_EVENT_SET) != 0;
    if (!gIsRunning) {
        std::thread(RunTimers).detach();
        gIsRunning = true;
    }
    UINT id = ++gLastID;
    gTimers[id] = timer;
    gChanged.notify_all();
    return id;
}

MMRESULT timeKillEvent(UINT id)
{
    std::lock_guard<std::mutex> lock(gLock);
    return gTimers.erase(id) != 0 ? TIMERR_NOERROR : 97;
}
