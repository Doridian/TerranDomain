#include "TSLocks.h"
#include "TSScheduler.h"

TSReadWriteLock::TSReadWriteLock(TSCriticalSection *writer, TSEvent *noReaders, TSEvent *canRead)
{
    mWriter = writer;
    mNoReaders = noReaders;
    mCanRead = canRead;
    mNoReaders->Set();
    mCanRead->Clear();
    mReadLockCount = 0;
}

TSReadWriteLock::~TSReadWriteLock()
{
    TSScheduler::DestroyCriticalSection(mWriter);
    TSScheduler::DestroyEvent(mNoReaders);
    TSScheduler::DestroyEvent(mCanRead);
}

// the first reader waits for the writer, the others for the first
void TSReadWriteLock::ReadLock()
{
    if (InterlockedIncrement(&mReadLockCount) == 1) {
        mNoReaders->Wait(INFINITE);
        mCanRead->Set();
    }
    mCanRead->Wait(INFINITE);
}

void TSReadWriteLock::ReadUnlock()
{
    if (InterlockedDecrement(&mReadLockCount) == 0) {
        mCanRead->Clear();
        mNoReaders->Set();
    }
}

void TSReadWriteLock::WriteLock()
{
    mWriter->Enter();
    mNoReaders->Wait(INFINITE);
}

void TSReadWriteLock::WriteUnlock()
{
    mNoReaders->Set();
    mWriter->Leave();
}
