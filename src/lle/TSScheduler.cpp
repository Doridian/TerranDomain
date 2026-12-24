#include "TSScheduler.h"

#include "ErrorSystem.h"
#include "TSThread.h"
#include "UShutdown.h"

#include <algorithm>

std::vector<TSThread *> TSScheduler::sThreads;

static bool sIsInitialized;

static void ShutdownThreads(bool)
{
    TSThread *thread = TSScheduler::GetCurrentThread();
    if (thread != 0)
        TSScheduler::DestroyThread(thread);
}

S32 TSInitialize()
{
    S32 result;

    sIsInitialized = true;
    if (URegisterShutdown(ShutdownThreads) == keseOK) {
        HANDLE handle;
        if (DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &handle,
                            THREAD_ALL_ACCESS, FALSE, DUPLICATE_SAME_ACCESS)) {
            result = TSScheduler::CreateThread(handle, GetCurrentThreadId(), false);
        } else {
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
            ESGetNativeError();
        }
    } else {
        result = kErrorFailed;
    }
    return result;
}

S32 TSScheduler::CreateCriticalSection(TSCriticalSection *&criticalSection)
{
    criticalSection = new TSCriticalSection;
    return criticalSection != 0 ? keseOK : kErrorNoMemory;
}

S32 TSScheduler::CreateEvent(TSEvent *&event, bool isManuallyReset)
{
    S32 result;
    void *handle = ::CreateEvent(0, isManuallyReset, 0, 0);
    if (handle != 0) {
        event = new TSEvent(handle, isManuallyReset);
        if (event == 0) {
            CloseHandle(handle);
            result = kErrorNoMemory;
        } else
            result = keseOK;
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}

S32 TSScheduler::CreateReadWriteLock(TSReadWriteLock *&lock)
{
    TSCriticalSection *writer = 0;
    TSEvent *noReaders = 0;
    TSEvent *canRead = 0;
    S32 result = CreateCriticalSection(writer);
    if (result == keseOK) {
        result = CreateEvent(noReaders, false);
        if (result == keseOK) {
            result = CreateEvent(canRead, true);
            if (result == keseOK) {
                lock = new TSReadWriteLock(writer, noReaders, canRead);
                if (lock == 0) {
                    DestroyCriticalSection(writer);
                    DestroyEvent(noReaders);
                    DestroyEvent(canRead);
                    result = kErrorNoMemory;
                }
            } else {
                DestroyCriticalSection(writer);
                DestroyEvent(noReaders);
            }
        } else {
            DestroyCriticalSection(writer);
        }
    }
    return result;
}

S32 TSScheduler::CreateThread(TSThread *&thread, U32 (*main)(void *), void *argument, U32 stackSize, bool isSuspended)
{
    thread = new TSThread(main, argument, stackSize, isSuspended);

    S32 result = keseOK;
    if (thread != 0) {
        sThreads.push_back(thread);
        result = thread->StartThread(stackSize);
    } else
        result = kErrorNoMemory;
    return result;
}

S32 TSScheduler::CreateThread(void *handle, U32 id, bool isSuspended)
{
    TSThread *thread = new TSThread(handle, id, isSuspended);
    if (thread != 0) {
        sThreads.push_back(thread);
        return keseOK;
    }
    return kErrorNoMemory;
}

void TSScheduler::DestroyCriticalSection(TSCriticalSection *criticalSection)
{
    delete criticalSection;
}

void TSScheduler::DestroyEvent(TSEvent *event)
{
    delete event;
}

void TSScheduler::DestroyReadWriteLock(TSReadWriteLock *lock)
{
    delete lock;
}

S32 TSScheduler::DestroyThread(TSThread *thread)
{
    S32 result = keseOK;
    if (thread != 0) {
        std::vector<TSThread *>::iterator found = std::find(sThreads.begin(), sThreads.end(), thread);
        if (found != sThreads.end()) {
            delete thread;
            sThreads.erase(found);
            result = keseOK;
        } else {
            result = kErrorNotFound;
        }
    }
    return result;
}

TSThread *TSScheduler::GetCurrentThread()
{
    TSThread *result = 0;
    U32 id = GetCurrentThreadId();
    for (U32 i = 0; i < sThreads.size(); i++) {
        if (sThreads[i]->mID == id) {
            result = sThreads[i];
            break;
        }
    }
    return result;
}

U32 TSScheduler::GetCurrentThreadIndex()
{
    U32 result = (U32)-1;
    U32 id = GetCurrentThreadId();
    for (U32 i = 0; i < sThreads.size(); i++) {
        if (sThreads[i]->mID == id) {
            result = i;
            break;
        }
    }
    return result;
}
