// The few things that the platform layer wants of the system and the standard library doesn't have: Host.cpp has them
// for POSIX and for Windows.
#ifndef TD_HOST_H
#define TD_HOST_H

#include <stddef.h>

struct HostFileInfo {
    bool mIsDirectory;
    bool mIsWritable;
    unsigned long long mSize;
    unsigned long long mWritten;        // 100 nanoseconds since 1601
};

// Files by number. All but HostOpen say whether it went well; errno has why not
enum { kHostRead = 1, kHostWrite = 2, kHostCreate = 4 };        // the last only if there is none
int HostOpen(const char *path, int how);                        // -1 if it can't
void HostClose(int file);
long HostRead(int file, void *data, size_t size);               // how much, or -1
long HostWrite(int file, const void *data, size_t size);
long long HostSeek(int file, long long by, int from);           // from SEEK_SET and so on; -1 if it can't
bool HostTruncate(int file, long long size);
bool HostGetInfo(int file, HostFileInfo &out);
bool HostGetInfo(const char *path, HostFileInfo &out);

// A file's bytes as memory, only to read; NULL if it can't. It may be closed after that
const void *HostMap(int file, size_t size);
void HostUnmap(const void *view, size_t size);

unsigned int HostGetProcess();
[[noreturn]] void HostExit(int code);       // at once, whatever other threads do; what's open is written before

#endif
