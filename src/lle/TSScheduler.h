// TSScheduler: makes and destroys threads, events and locks (lle's exports).
#ifndef LLE_TSSCHEDULER_H
#define LLE_TSSCHEDULER_H

#include "LLEApi.h"
#include "TSLocks.h"

#include <vector>

class TSThread;

LLE_API S32 TSInitialize();

class LLE_API TSScheduler {
public:
    static S32 CreateCriticalSection(TSCriticalSection *&criticalSection);
    static S32 CreateEvent(TSEvent *&event, bool isManuallyReset = false);
    static S32 CreateReadWriteLock(TSReadWriteLock *&lock);
    static S32 CreateThread(TSThread *&thread, U32 (*main)(void *), void *argument, U32 stackSize = 0,
                            bool isSuspended = false);
    static void DestroyCriticalSection(TSCriticalSection *criticalSection);
    static void DestroyEvent(TSEvent *event);
    static void DestroyReadWriteLock(TSReadWriteLock *lock);
    static S32 DestroyThread(TSThread *thread);
    static TSThread *GetCurrentThread();
    static U32 GetCurrentThreadIndex();

private:
    friend LLE_API S32 TSInitialize();

    // for the thread that's there already
    static S32 CreateThread(void *handle, U32 id, bool isSuspended);

    static std::vector<TSThread *> sThreads;
};

#endif
