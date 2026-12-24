#include "TSLocks.h"

TSCriticalSection::TSCriticalSection()
{
    mCount = 0;
    mThreadID = 0;
    InitializeCriticalSection(&mCriticalSection);
}

TSCriticalSection::~TSCriticalSection()
{
    DeleteCriticalSection(&mCriticalSection);
}

void TSCriticalSection::Enter()
{
    EnterCriticalSection(&mCriticalSection);
    if (++mCount == 1)
        mThreadID = GetCurrentThreadId();
}

void TSCriticalSection::Leave()
{
    if (--mCount == 0)
        mThreadID = 0;
    LeaveCriticalSection(&mCriticalSection);
}
