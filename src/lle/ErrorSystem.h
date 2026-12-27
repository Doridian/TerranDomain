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
    kErrorAlreadyDone = 2,      // it exists, is locked, was opened already
    keseAlready = 2,            // (the same, by the name in a condition: ee:0053845b)
    kErrorNotFound = 3,
    kErrorNotOpen = 4,
    kErrorRunning = 5,          // a timer can't be changed while it runs
    kErrorIsOpen = 5,
    kErrorNoMoreFiles = 7,
    kErrorNotSent = 7,          // a message was dropped
    kErrorNoMemory = 8,
    kErrorIncomplete = 9,       // fewer bytes than asked for
    kErrorFailed = 9,
    kErrorOutOfRange = 10,
    kErrorNotSupported = 13,
    kErrorPathTooLong = 14,     // and FSDebugFile's for a short read or write
    kErrorNotWritable = 15,
    kErrorNotReadable = 16,
    kErrorTimeout = 17,
    kErrorEndOfFile = 18,
    kErrorNotCompressed = 19,
    kErrorAlreadyCompressed = 20,
    kErrorCompression = 21,     // PKWARE's says no
    kErrorDoesNotFit = 22       // the compressed data into its buffer
};

class FSFileSpec;

#ifndef PORT
LLE_API void ESInitialize(HINSTANCE instance);
#endif
// errors go to a file in the given one's directory. They don't in this build:
// it only opens and closes the file
LLE_API S32 ESBeginRecording(FSFileSpec &file);
LLE_API S32 ESEndRecording();

// for the debugger. Filter.txt says which: "-" as its first line shows all
// but the texts with one of the next lines in them, "+" only those. A text
// that starts with ! is always shown
LLE_API void ESDebugOut(const char *format, ...);
LLE_API extern bool gErrorSystemFiltersInitialized;

// what the system's function that failed gave as its reason
LLE_API U32 ESGetNativeError();
LLE_API U32 ESRecordNativeError(U32 error);
// these do nothing in this build
LLE_API void ESDumpStack(U32);
LLE_API void ESReportMessage(const char *format, ...);
LLE_API void ESQuietVerify(const char *file, U32 line, const char *condition);
LLE_API void ESVerify(const char *file, U32 line, const char *condition);

// The original's macro passes __FILE__ and __LINE__. To match, they are the
// original's here: its directory for the sources, and the line.
#define ES_VERIFY_AT(file, line, condition) \
    if (!(condition)) \
        ESVerify(file, line, #condition)
#define ES_SOURCE(path) "C:\\sssi development\\Low-Level Engine\\" path

#endif
