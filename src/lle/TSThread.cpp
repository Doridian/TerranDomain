#include "TSThread.h"

#include "ErrorSystem.h"
#include "TSScheduler.h"

#include <objbase.h>
#include <process.h>

#define THIS_FILE ES_SOURCE("Thread System\\TSThread.cpp")

TSThread::TSThread(U32 (*main)(void *), void *argument, U32, bool isSuspended)
{
    mMain = main;
    mArgument = argument;
    mIsSuspended = isSuspended;
    ES_VERIFY_AT(THIS_FILE, 46, TSScheduler::CreateCriticalSection(this->mMessageLock) == keseOK);
}

TSThread::TSThread(void *handle, U32 id, bool isSuspended)
{
    mHandle = handle;
    mID = id;
    mMain = 0;
    mArgument = 0;
    mIsSuspended = isSuspended;
    ES_VERIFY_AT(THIS_FILE, 66, TSScheduler::CreateCriticalSection(this->mMessageLock) == keseOK);
}

TSThread::~TSThread()
{
    CloseHandle(mHandle);
    TSScheduler::DestroyCriticalSection(mMessageLock);
}

U32 TSThread::GetExitCode()
{
    U32 result;
    if (!GetExitCodeThread(mHandle, &result)) {
        ESRecordNativeError(GetLastError());
        ESGetNativeError();
        result = 0;
    }
    return result;
}

S32 TSThread::GetPriority()
{
    S32 result = GetThreadPriority(mHandle);
    if (result == THREAD_PRIORITY_ERROR_RETURN) {
        ESRecordNativeError(GetLastError());
        ESGetNativeError();
    }
    return result;
}

unsigned long __stdcall TSThread::POSIXThreadMain(void *thread)
{
    U32 result;
    S32 initialized = CoInitialize(0);
    if (initialized == S_OK || initialized == S_FALSE) {
        result = ((TSThread *)thread)->mMain(((TSThread *)thread)->mArgument);
        CoUninitialize();
    } else {
        result = (U32)-1;
    }
    _endthreadex(result);
    return result;
}

// tries until there's room in the queue
S32 TSThread::Post(U32 message, void *first, void *second, bool isImportant)
{
    BOOL isPosted = FALSE;
    while (!isPosted) {
        isPosted = PostThreadMessage(mID, message, (WPARAM)first, (LPARAM)second);
        if (!isPosted)
            Sleep(1);
    }
    if (isImportant == true) {
        mMessageLock->Enter();
        mMessages.push_back(message);
        mMessageLock->Leave();
    }
    return keseOK;
}

// Windows' own messages are handled here
S32 TSThread::Receive(U32 &message, void *&first, void *&second)
{
    S32 result = kErrorNotFound;
    MSG received;
    if (PeekMessage(&received, 0, 0, 0, PM_REMOVE)) {
        mMessageLock->Enter();
        if (received.message != WM_QUIT && (received.hwnd != 0 || received.message < WM_USER)) {
            TranslateMessage(&received);
            DispatchMessage(&received);
            result = mMessages.size() > 0 ? keseOK : kErrorNotFound;
        } else {
            result = keseOK;
        }
        message = received.message;
        first = (void *)received.wParam;
        second = (void *)received.lParam;
        if (mMessages.size() > 0) {
            mMessages.front();
            mMessages.pop_front();
        }
        mMessageLock->Leave();
    }
    return result;
}

S32 TSThread::Resume()
{
    U32 count = ResumeThread(mHandle);
    S32 result;
    if (count == 0) {
        result = kErrorNotRunning;
    } else if (count == 1) {
        result = keseOK;
        mIsSuspended = false;
    } else if (count != (U32)-1) {
        result = keseOK;
    } else {
        ESRecordNativeError(GetLastError());
        result = kErrorNative;
    }
    return result;
}

void TSThread::SetName(UString &name)
{
    SetThreadName(mID, name);
    mName = name;
}

// for a debugger; not in this build
void TSThread::SetThreadName(U32, const char *)
{
}

S32 TSThread::StartThread(U32 stackSize)
{
    void *handle = 0;
    U32 id = 0;
    for (U32 tries = 0; tries < 100 && handle == 0; tries++) {
        handle = ::CreateThread(0, stackSize, WIN32ThreadMain, this, mIsSuspended ? CREATE_SUSPENDED : 0, &id);
        if (handle == 0) {
            GetLastError();
            Sleep(1);
        }
    }
    if (handle != 0) {
        mHandle = handle;
        mID = id;
    } else {
        ES_VERIFY_AT(THIS_FILE, 381, "Thread could not be created" == NULL);
    }
    return keseOK;
}

S32 TSThread::SetPriority(S32 priority)
{
    if (SetThreadPriority(mHandle, priority))
        return keseOK;
    ESRecordNativeError(GetLastError());
    return kErrorNative;
}

S32 TSThread::Suspend()
{
    if (SuspendThread(mHandle) != (U32)-1) {
        mIsSuspended = true;
        return keseOK;
    }
    ESRecordNativeError(GetLastError());
    return kErrorNative;
}

S32 TSThread::Terminate()
{
    if (TerminateThread(mHandle, 0))
        return keseOK;
    ESRecordNativeError(GetLastError());
    return kErrorNative;
}

unsigned long __stdcall TSThread::WIN32ThreadMain(void *thread)
{
    U32 result;
    S32 initialized = CoInitialize(0);
    if (initialized == S_OK || initialized == S_FALSE) {
        result = ((TSThread *)thread)->mMain(((TSThread *)thread)->mArgument);
        CoUninitialize();
    } else {
        result = (U32)-1;
    }
    ExitThread(result);
    return result;
}
