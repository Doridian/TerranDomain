// The thread system's critical section, event and read-write lock (lle's
// exports). Made and destroyed by TSScheduler only.
#ifndef LLE_TSLOCKS_H
#define LLE_TSLOCKS_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

#ifndef PORT
#include <windows.h>
#endif

class LLE_API TSCriticalSection {
public:
    void Enter();
    void Leave();

private:
    friend class TSScheduler;

    TSCriticalSection();
    ~TSCriticalSection();

    CRITICAL_SECTION mCriticalSection;
    U32 mThreadID;              // who's in it, 0 for no one
    U32 mCount;                 // how often it entered
};

class LLE_API TSEvent {
public:
    S32 Set();
    S32 Clear();
    S32 Wait(U32 milliseconds);
    bool GetIsManuallyReset() { return mIsManuallyReset; }
    operator void *() const { return mHandle; }

private:
    friend class TSScheduler;

    TSEvent(void *handle, bool isManuallyReset);
    ~TSEvent();

    void *mHandle;
    bool mIsManuallyReset;
};

class LLE_API TSReadWriteLock {
public:
    void ReadLock();
    void ReadUnlock();
    void WriteLock();
    void WriteUnlock();
    S32 GetReadLockCount() const { return mReadLockCount; }

private:
    friend class TSScheduler;

    TSReadWriteLock(TSCriticalSection *writer, TSEvent *noReaders, TSEvent *canRead);
    ~TSReadWriteLock();

    TSCriticalSection *mWriter;
    TSEvent *mNoReaders;
    TSEvent *mCanRead;
    long mReadLockCount;
};

ASSERT_SIZE(TSCriticalSection, 0x20);
ASSERT_SIZE(TSEvent, 0x8);
ASSERT_SIZE(TSReadWriteLock, 0x10);

#endif
