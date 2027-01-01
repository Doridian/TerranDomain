#include "Host.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#ifdef __EMSCRIPTEN__
extern "C" void HostEndProgram(int code);           // port/web/library.ts
#endif
#ifdef _WIN32
#include <io.h>

// The real ones, by hand: Windows' own header doesn't go with the port's, which has its names (include/windows.h)
extern "C" {
void *CreateFileMappingA(void *file, void *, unsigned long protection, unsigned long, unsigned long, const char *);
void *MapViewOfFile(void *mapping, unsigned long access, unsigned long, unsigned long, size_t size);
int UnmapViewOfFile(const void *view);
int CloseHandle(void *handle);
unsigned long GetCurrentProcessId();
}

typedef struct _stat64 Info;

static void Tell(const Info &about, HostFileInfo &out)
{
    out.mIsDirectory = (about.st_mode & _S_IFMT) == _S_IFDIR;
    out.mIsWritable = (about.st_mode & _S_IWRITE) != 0;
    out.mSize = (unsigned long long)about.st_size;
    out.mWritten = ((unsigned long long)about.st_mtime + 11644473600ull) * 10000000ull;
}

int HostOpen(const char *path, int how)
{
    int flags = (how & kHostWrite ? how & kHostRead ? _O_RDWR : _O_WRONLY : _O_RDONLY) | _O_BINARY | _O_NOINHERIT;
    return _open(path, how & kHostCreate ? flags | _O_CREAT | _O_EXCL : flags, _S_IREAD | _S_IWRITE);
}

void HostClose(int file) { _close(file); }
long HostRead(int file, void *data, size_t size) { return _read(file, data, (unsigned int)size); }
long HostWrite(int file, const void *data, size_t size) { return _write(file, data, (unsigned int)size); }
long long HostSeek(int file, long long by, int from) { return _lseeki64(file, by, from); }
bool HostTruncate(int file, long long size) { return _chsize_s(file, size) == 0; }

bool HostGetInfo(int file, HostFileInfo &out)
{
    Info about;
    if (_fstat64(file, &about) != 0)
        return false;
    Tell(about, out);
    return true;
}

bool HostGetInfo(const char *path, HostFileInfo &out)
{
    Info about;
    if (_stat64(path, &about) != 0)
        return false;
    Tell(about, out);
    return true;
}

const void *HostMap(int file, size_t size)
{
    enum { kReadOnly = 2, kMapRead = 4 };
    void *mapping = CreateFileMappingA((void *)_get_osfhandle(file), NULL, kReadOnly, 0, 0, NULL);
    void *view = mapping != NULL ? MapViewOfFile(mapping, kMapRead, 0, 0, size) : NULL;
    if (mapping != NULL)
        CloseHandle(mapping);
    return view;
}

void HostUnmap(const void *view, size_t) { UnmapViewOfFile(view); }
unsigned int HostGetProcess() { return (unsigned int)GetCurrentProcessId(); }

#else
#include <sys/mman.h>
#include <unistd.h>

static void Tell(const struct stat &about, HostFileInfo &out)
{
    out.mIsDirectory = S_ISDIR(about.st_mode);
    out.mIsWritable = (about.st_mode & S_IWUSR) != 0;
    out.mSize = (unsigned long long)about.st_size;
#ifdef __APPLE__
    const struct timespec &written = about.st_mtimespec;
#else
    const struct timespec &written = about.st_mtim;
#endif
    out.mWritten = ((unsigned long long)written.tv_sec + 11644473600ull) * 10000000ull + written.tv_nsec / 100;
}

int HostOpen(const char *path, int how)
{
    int flags = (how & kHostWrite ? how & kHostRead ? O_RDWR : O_WRONLY : O_RDONLY) | O_CLOEXEC;
    return open(path, how & kHostCreate ? flags | O_CREAT | O_EXCL : flags, 0644);
}

void HostClose(int file) { close(file); }

long HostRead(int file, void *data, size_t size)
{
    long count;
    do
        count = read(file, data, size);
    while (count < 0 && errno == EINTR);
    return count;
}

long HostWrite(int file, const void *data, size_t size)
{
    long count;
    do
        count = write(file, data, size);
    while (count < 0 && errno == EINTR);
    return count;
}

long long HostSeek(int file, long long by, int from) { return lseek(file, by, from); }
bool HostTruncate(int file, long long size) { return ftruncate(file, size) == 0; }

bool HostGetInfo(int file, HostFileInfo &out)
{
    struct stat about;
    if (fstat(file, &about) != 0)
        return false;
    Tell(about, out);
    return true;
}

bool HostGetInfo(const char *path, HostFileInfo &out)
{
    struct stat about;
    if (stat(path, &about) != 0)
        return false;
    Tell(about, out);
    return true;
}

const void *HostMap(int file, size_t size)
{
    void *view = mmap(NULL, size, PROT_READ, MAP_PRIVATE, file, 0);
    return view == MAP_FAILED ? NULL : view;
}

void HostUnmap(const void *view, size_t size) { munmap((void *)view, size); }
unsigned int HostGetProcess() { return (unsigned int)getpid(); }
#endif

void HostExit(int code)
{
    fflush(NULL);
#ifdef __EMSCRIPTEN__
    HostEndProgram(code);
#endif
    _Exit(code);
}
