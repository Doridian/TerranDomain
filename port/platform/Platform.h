// What the port's own code says to its platform layer. The layer has bodies for the functions that
// port/include/ declares (docs/PORT.md, "The platform layer"); src/ knows only those.
#ifndef TD_PLATFORM_H
#define TD_PLATFORM_H

#include <string>

#include <windows.h>

// --- Files.cpp: the engine's paths ("C:\DATA\...", any case) on the system's directories

// Puts a directory of the system in a drive. The first of a drive is on top: what is there hides the same
// name in those below, and only it is written to, if it may be. A file of a lower one that is opened for
// writing is copied up first. The current directory is C:\.
void PlatformMount(char drive, const std::string &directory, bool isWritable);
void PlatformUnmountAll();

// Where the system has the file, or would have it if it were written; empty if it can't be.
std::string PlatformFindFile(const char *path);
std::string PlatformFindFileToWrite(const char *path);

// --- Threads.cpp

void PlatformSetLastError(DWORD error);

// What a HANDLE of the layer points to; CloseHandle deletes it.
class PlatformHandle {
public:
    virtual ~PlatformHandle() {}
    // whether a wait for it is over; it takes what the wait takes. The lock of all handles is held
    virtual bool Take() { return true; }
};

// WaitForMultipleObjects for any of them
DWORD PlatformWait(DWORD count, const HANDLE *handles, DWORD milliseconds);

#endif
