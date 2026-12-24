// The error system: results, and the checks that stop the program (lle's
// exports, "Error System.cpp").
#ifndef LLE_ERRORSYSTEM_H
#define LLE_ERRORSYSTEM_H

#include "LLEApi.h"

#ifndef PORT
#include <windows.h>
#endif

// What functions return as S32. keseOK is the original's name (in the
// conditions ESVerify gets); the others' names are ours.
enum {
    keseOK = 0,
    kErrorNative = 1,           // the system's, see ESGetNativeError
    kErrorNotRunning = 2,       // resuming what wasn't suspended, closing what wasn't open
    kErrorNotFound = 3,
    kErrorRunning = 5,          // a timer can't be changed while it runs
    kErrorNoMemory = 8,
    kErrorIncomplete = 9,       // fewer bytes than asked for
    kErrorTimeout = 17
};

LLE_API void ESDebugOut(const char *format, ...);
LLE_API U32 ESGetNativeError();
LLE_API U32 ESRecordNativeError(U32 error);
LLE_API void ESQuietVerify(const char *file, U32 line, const char *condition);
LLE_API void ESVerify(const char *file, U32 line, const char *condition);

// The original's macro passes __FILE__ and __LINE__. To match, they are the
// original's here: its directory for the sources, and the line.
#define ES_VERIFY_AT(file, line, condition) \
    if (!(condition)) \
        ESVerify(file, line, #condition)
#define ES_SOURCE(path) "C:\\sssi development\\Low-Level Engine\\" path

#endif
