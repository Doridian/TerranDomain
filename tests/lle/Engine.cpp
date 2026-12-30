// The error and thread systems, the time, reference counts, the system's version.
#include "../difftest/Difftest.h"

#define private public
#include "../../src/lle/ESCallerLog.h"
#include "../../src/lle/TMTimer.h"
#include "../../src/lle/TSScheduler.h"
#include "../../src/lle/TSThread.h"
#include "../../src/lle/UReferenceCounter.h"

#include <stdio.h>

static __int64 RandomBig(Test &t)
{
    __int64 high = t.Random();
    high <<= t.OneIn(2) ? 0 : 20;
    return high | t.Random();
}

DIFFTEST(OSType, "UGetOSType")
{
    U32 (*getOSType)();
    t.Function(getOSType);
    // every version there can be, with the bit of Windows 95 and without
    while (t.Case(0x20000)) {
        U32 version = t.GetCase() - 1;
        gSystem.mVersion = (version & 0x10000) << 15 | (version & 0xffff) | ((version & 1) != 0 ? 0x05550000 : 0);
        t.Put(getOSType());
    }
}

DIFFTEST(TimeInitialize, "TMInitialize")
{
    S32 (*initialize)();
    U32 (*getTime)();
    __int64 (*getMicroTime)();
    t.Function(initialize);
    t.Find("TMGetTime", getTime);
    t.Find("TMGetMicroTime", getMicroTime);
    while (t.Case(1000)) {
        gSystem.mFrequency = t.OneIn(3) ? 0 : RandomBig(t) & 0xffffffff;
        gSystem.mCounter = RandomBig(t);
        gSystem.mTime = t.Random();
        t.Put(initialize());
        t.Put(gSystem.mPeriods);
        // whether it uses the counter
        t.Put(getTime());
        __int64 micro = getMicroTime();
        t.Put(&micro, sizeof(micro));
    }
}

DIFFTEST(PollConstruct, "??0TMPoll@@QAE@KK_N@Z")
{
    void (TMPoll::*construct)(U32, U32, bool);
    U32 (TMPoll::*poll)();
    U32 (TMPoll::*getTimeLeft)() const;
    __int64 *frequency;
    t.Function(construct);
    t.Find("TMPoll::Poll", poll);
    t.Find("TMPoll::GetTimeLeft", getTimeLeft);
    t.Find("TMPoll::sCounterFrequency", frequency);
    while (t.Case(5000)) {
        gSystem.mFrequency = t.OneIn(3) ? 0 : RandomBig(t);
        gSystem.mCounter = RandomBig(t);
        gSystem.mTime = t.Random();
        TMPoll *timer = (TMPoll *)operator new(sizeof(TMPoll));
        U32 interval = t.OneIn(2) ? t.Random(1, 100) : t.Random() | 1;
        U32 units = t.Random(0, 2);
        bool isRunning = t.OneIn(2);
        (timer->*construct)(interval, units, isRunning);
        t.Put(timer, sizeof(*timer));
        t.Put(frequency, sizeof(*frequency));
        gSystem.mTime += t.Random(0, 10000);
        t.Put((timer->*getTimeLeft)());
        t.Put((timer->*poll)());
        operator delete(timer);
    }
}

DIFFTEST(TimerConstruct, "??0TMTimer@@QAE@KK_N@Z")
{
    void (TMTimer::*construct)(U32, U32, bool);
    t.Function(construct);
    while (t.Case(5000)) {
        TMTimer *timer = (TMTimer *)operator new(sizeof(TMTimer));
        U32 interval = t.OneIn(2) ? t.Random(0, 5000) : t.Random();
        U32 units = t.Random(0, 2);
        bool isRepeating = t.OneIn(2);
        (timer->*construct)(interval, units, isRepeating);
        t.Put(timer->mCallback == 0);
        t.Put(timer->mArgument == 0);
        t.Put(timer->mEvent == 0);
        t.Put(&timer->mType, (char *)&timer->mIsRunning + 1 - (char *)&timer->mType);
        t.PutOwn(timer, sizeof(*timer));    // and what it doesn't set
        operator delete(timer);
    }
}

static U32 Answer(void *argument)
{
    return *(U32 *)argument + 1;
}

DIFFTEST(CreateThread, "?CreateThread@TSScheduler@@SAJAAPAVTSThread@@P6AKPAX@Z1K_N@Z")
{
    S32 (*create)(TSThread *&, U32 (*)(void *), void *, U32, bool);
    S32 (*destroy)(TSThread *);
    std::vector<TSThread *> *threads;
    t.Function(create);
    t.Find("TSScheduler::DestroyThread", destroy);
    t.Find("TSScheduler::sThreads", threads);
    while (t.Case(60)) {
        U32 number = t.Random(0, 1000000);
        bool isSuspended = t.OneIn(3);
        bool fails = t.OneIn(5);
        if (fails && t.IsNotForPort())
            continue;
        TSThread *thread = (TSThread *)1;
        gSystem.mFailingNew = fails ? 1 : 0;
        U32 stackSize = t.OneIn(2) ? 0 : 65536;
        t.Put(create(thread, Answer, &number, stackSize, isSuspended));
        t.Put(thread == 0);
        t.Put(threads->size());
        if (thread == 0)
            continue;
        t.Put(threads->back() == thread);
        t.Put(thread->mMain == Answer);
        t.Put(thread->mArgument == &number);
        t.Put(thread->mIsSuspended);
        t.Put(thread->mID != 0);
        t.Put((const char *)thread->mName);
        t.Put(thread->mMessages.size());
        if (isSuspended)
            t.Put(ResumeThread(thread->mHandle));       // how often it was
        t.Put(WaitForSingleObject(thread->mHandle, 10000));
        DWORD code = 0;
        GetExitCodeThread(thread->mHandle, &code);
        t.Put(code);
        if (t.OneIn(2))
            t.Put(destroy(thread));
    }
}

typedef UReferenceCounter Counter;

DIFFTEST(Reference, "?Reference@UReferenceCounter@@QAEXKPBD@Z")
{
    static const char kOwners[5][8] = { "one", "two", "three", "four", "five" };    // sorted by address
    static char sCounters[8][sizeof(Counter)];      // at the same addresses for both, as they're keys
    void (Counter::*reference)(U32, const char *);
    void (Counter::*dereference)(U32, const char *);
    Counter::BucketMap *buckets;
    t.Function(reference);
    t.Find("UReferenceCounter::DereferenceWithoutDecrementingCount", dereference);
    t.Find("UReferenceCounter::sReferenceDebugInfo", buckets);
    memset(sCounters, 0, sizeof(sCounters));
    while (t.Case(3000)) {
        for (S32 i = t.Random(1, 20); i > 0; i--) {
            Counter *counter = (Counter *)sCounters[t.Random(0, 7)];
            U32 bucket = t.Random(0, 4);
            const char *owner = kOwners[t.Random(0, 4)];
            if (t.OneIn(2))
                (counter->*reference)(bucket, owner);
            else
                (counter->*dereference)(bucket, owner);
        }
        for (S32 which = 0; which < 8; which++)
            t.Put(((Counter *)sCounters[which])->mReferenceCount);
        t.PutOwn(sCounters, sizeof(sCounters));
        t.Put(buckets->size());
        Counter::BucketMap::iterator objects;
        Counter::ObjectMap::iterator references;
        Counter::ReferenceMap::iterator one;
        for (objects = buckets->begin(); objects != buckets->end(); ++objects) {
            t.Put(objects->first);
            t.Put(objects->second->size());
            for (references = objects->second->begin(); references != objects->second->end(); ++references) {
                t.Put(((char *)references->first - sCounters[0]) / (S32)sizeof(Counter));
                t.Put(references->second->size());
                for (one = references->second->begin(); one != references->second->end(); ++one) {
                    t.Put(one->first);
                    t.Put(one->second);
                }
            }
        }
    }
}

static void PutLog(Test &t, ESCallerLog &log)
{
    t.PutOwn(&log.mCallers, 2);    // its empty objects: bytes that nothing sets, but copied
    t.Put(log.mCallers.size());
    std::map<UString, U32>::iterator caller;
    for (caller = log.mCallers.begin(); caller != log.mCallers.end(); ++caller) {
        t.Put((const char *)caller->first);
        t.Put(caller->second);
    }
    t.Put((const char *)log.mName);
    t.Put(log.mInterval);
    t.Put(log.mCallsSinceReport);
    t.Put(log.mReportsByItself);
}

// a caller log of its side's making, with some calls
static ESCallerLog *MakeLog(Test &t)
{
    void (ESCallerLog::*construct)(const UString &, bool, U32);
    void (ESCallerLog::*record)(const UString &);
    t.Find("??0ESCallerLog@@QAE@ABVUString@@_NK@Z", construct);
    t.Find("ESCallerLog::RecordCaller", record);
    ESCallerLog *log = (ESCallerLog *)operator new(sizeof(ESCallerLog));
    bool reportsByItself = t.OneIn(3);
    U32 interval = t.Random(0, 5);
    (log->*construct)(UString("a log"), reportsByItself, interval);
    for (S32 i = t.OneIn(8) ? 0 : t.Random(1, 60); i > 0; i--) {
        char name[8];
        t.RandomText(name, 3, "abc");
        (log->*record)(UString(name));
    }
    return log;
}

static void DestroyLog(Test &t, ESCallerLog *log)
{
    void (ESCallerLog::*destroy)();
    t.Find("ESCallerLog::~ESCallerLog", destroy);
    (log->*destroy)();
    operator delete(log);
}

DIFFTEST(CallerLogCopy, "??0ESCallerLog@@QAE@ABV0@@Z")
{
    void (ESCallerLog::*copy)(const ESCallerLog &);
    t.Function(copy);
    while (t.Case(2000)) {
        ESCallerLog *log = MakeLog(t);
        ESCallerLog *copied = (ESCallerLog *)operator new(sizeof(ESCallerLog));
        (copied->*copy)(*log);
        PutLog(t, *log);
        DestroyLog(t, log);
        PutLog(t, *copied);
        DestroyLog(t, copied);
    }
}

// what it finds out goes nowhere: its use of the heap is all there is to see
DIFFTEST(CallerLogReport, "ESCallerLog::Report")
{
    void (ESCallerLog::*report)();
    t.Function(report);
    while (t.Case(2000)) {
        ESCallerLog *log = MakeLog(t);
        (log->*report)();
        PutLog(t, *log);
        DestroyLog(t, log);
    }
}

DIFFTEST(IsShown, "IsShown")
{
    static const char *const kLines[] = {
        "-", "+", ";", "; a comment", "one", "two", "", "o", "!", "a long line, longer than fifty-nine characters: 123456789 123456789"
    };
    bool (*isShown)(const char *);
    bool *isInitialized;
    UString *volume;
    UString *directory;
    t.Function(isShown);
    t.Find("gErrorSystemFiltersInitialized", isInitialized);
    t.Find("gStartupVolume", volume);
    t.Find("gStartupDirectory", directory);
    while (t.Case(300)) {
        char path[MAX_PATH];
        S32 i;
        strcpy(path, t.EmptyDirectory());
        *directory = path + 2;
        path[2] = '\0';
        *volume = path;
        if (t.OneIn(20))
            *volume = "";
        if (!t.OneIn(20)) {
            sprintf(path, "%sFilter.txt", t.EmptyDirectory());
            FILE *file = fopen(path, "wb");
            for (i = t.Random(0, 6); i > 0; i--) {
                const char *line = kLines[t.Random(0, 9)];
                fprintf(file, i == 1 && t.OneIn(2) ? "%s" : t.OneIn(5) ? "%s\r\n" : "%s\n", line);
            }
            fclose(file);
        }
        *isInitialized = false;
        for (i = 0; i < 20; i++) {
            char text[64];
            t.RandomText(text, 6, "onetw!;- ");
            if (t.OneIn(3))
                strcat(text, kLines[t.Random(0, 8)]);
            t.Put(isShown(text));
        }
        t.Put(*isInitialized);
    }
    t.EmptyDirectory();
}
