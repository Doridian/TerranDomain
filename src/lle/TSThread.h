// TSThread: a thread and its message queue (lle's exports). Messages go
// through Windows' queue of the thread; those marked are listed here as well.
#ifndef LLE_TSTHREAD_H
#define LLE_TSTHREAD_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "TSLocks.h"
#include "UString.h"

#include <deque>

#undef Yield                // winbase.h has an empty macro

class LLE_API TSThread {
public:
    static void ForceYield() {}
    static void SetThreadName(U32 id, const char *name);
    static void Yield(U32 milliseconds) { Sleep(milliseconds); }

    U32 GetExitCode();
    UString &GetName() { return mName; }
    S32 GetPriority();
    bool IsSuspended() const { return mIsSuspended; }
    bool IsTerminated() { return GetExitCode() != STILL_ACTIVE; }
    void LockMessageQueue() { mMessageLock->Enter(); }
    S32 Post(U32 message, void *first, void *second, bool isImportant);
    // kErrorNotFound when there is none
    S32 Receive(U32 &message, void *&first, void *&second);
    S32 Resume();
    void SetName(UString &name);
    S32 SetPriority(S32 priority);
    S32 Suspend();
    S32 Terminate();
    void UnlockMessageQueue() { mMessageLock->Leave(); }

private:
    friend class TSScheduler;

    TSThread(U32 (*main)(void *), void *argument, U32 stackSize, bool isSuspended);
    TSThread(void *handle, U32 id, bool isSuspended);
    ~TSThread();

    S32 StartThread(U32 stackSize);
    static unsigned long __stdcall POSIXThreadMain(void *thread);
    static unsigned long __stdcall WIN32ThreadMain(void *thread);

    TSCriticalSection *mMessageLock;
    std::deque<U32> mMessages;
    UString mName;
    U32 (*mMain)(void *);       // 0 for the thread that was there already
    void *mArgument;
    void *mHandle;
    U32 mID;
    bool mIsSuspended;
};

ASSERT_SIZE(TSThread, 0x3c);

#endif
