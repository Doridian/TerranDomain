#include "ErrorSystem.h"
#include "TSLocks.h"

TSEvent::TSEvent(void *handle, bool isManuallyReset)
{
    mHandle = handle;
    mIsManuallyReset = isManuallyReset;
}

TSEvent::~TSEvent()
{
    CloseHandle(mHandle);
}

S32 TSEvent::Set()
{
    S32 result;
    if (SetEvent(mHandle)) {
        result = keseOK;
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}

S32 TSEvent::Clear()
{
    S32 result;
    if (ResetEvent(mHandle)) {
        result = keseOK;
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}

S32 TSEvent::Wait(U32 milliseconds)
{
    S32 result;
    U32 waited = WaitForSingleObject(mHandle, milliseconds);
    if (waited == WAIT_TIMEOUT) {
        result = kErrorTimeout;
    } else if (waited != WAIT_FAILED) {
        result = keseOK;
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}
