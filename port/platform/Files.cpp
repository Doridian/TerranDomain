// Windows' files over the standard library and Host.h.
// first: they aren't meant for windows.h's min and max
#include <algorithm>
#include <errno.h>
#include <filesystem>
#include <map>
#include <mutex>
#include <vector>

#include "Host.h"
#include "Platform.h"

namespace fs = std::filesystem;

enum { kErrorFileNotFound = 2, kErrorPathNotFound = 3, kErrorAccessDenied = 5, kErrorInvalidHandle = 6,
       kErrorWrite = 29, kErrorInvalidParameter = 87, kErrorDirectoryNotEmpty = 145 };

struct Layer {
    fs::path mDirectory;
    bool mIsWritable;
};

struct Place {
    char mDrive;
    std::vector<std::string> mNames;
};

// never destroyed: threads may still run when the program ends
// functions: the constructors of the engine's globals come here before ours have run
static std::mutex &TheLock() { static std::mutex &made = *new std::mutex; return made; }
static std::map<char, std::vector<Layer> > &Drives() { static std::map<char, std::vector<Layer> > &made = *new std::map<char, std::vector<Layer> >; return made; }

static char Upper(char c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }

static bool IsSameName(const std::string &a, const std::string &b)
{
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return Upper(x) == Upper(y); });
}

static bool IsNameBefore(const std::string &a, const std::string &b)
{
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                        [](char x, char y) { return (unsigned char)Upper(x) < (unsigned char)Upper(y); });
}

void PlatformMount(char drive, const std::string &directory, bool isWritable)
{
    std::lock_guard<std::mutex> lock(TheLock());
    Layer layer = { fs::absolute(directory), isWritable };
    Drives()[Upper(drive)].push_back(layer);
}

void PlatformUnmountAll()
{
    std::lock_guard<std::mutex> lock(TheLock());
    Drives().clear();
}

static std::vector<Layer> LayersOf(char drive)
{
    std::lock_guard<std::mutex> lock(TheLock());
    std::map<char, std::vector<Layer> >::iterator found = Drives().find(drive);
    return found != Drives().end() ? found->second : std::vector<Layer>();
}

static Place Parse(const char *path)
{
    Place place;
    place.mDrive = 'C';
    if (path[0] != 0 && path[1] == ':') {
        place.mDrive = Upper(path[0]);
        path += 2;
    }
    std::string name;
    for (;; path++) {
        if (*path != 0 && *path != '\\' && *path != '/') {
            name += *path;
            continue;
        }
        if (name == "..") {
            if (!place.mNames.empty())
                place.mNames.pop_back();
        } else if (!name.empty() && name != ".") {
            place.mNames.push_back(name);
        }
        name.clear();
        if (*path == 0)
            return place;
    }
}

// What a directory of a layer that's only read has, by the names without case; of several, the first by name. Kept, as
// it doesn't change, and asking is slow in a browser.
struct NameBefore {
    bool operator()(const std::string &a, const std::string &b) const { return IsNameBefore(a, b); }
};
typedef std::map<std::string, std::set<std::string>, NameBefore> Listing;

static std::string NameIn(const fs::path &directory, const std::string &name)
{
    static std::mutex &sAccess = *new std::mutex;
    static std::map<std::string, Listing> &sListings = *new std::map<std::string, Listing>;
    std::lock_guard<std::mutex> lock(sAccess);
    std::map<std::string, Listing>::iterator kept = sListings.find(directory.string());
    if (kept == sListings.end()) {
        std::error_code error;
        Listing listing;
        for (fs::directory_iterator at(directory, error), end; !error && at != end; at.increment(error))
            listing[at->path().filename().string()].insert(at->path().filename().string());
        kept = sListings.emplace(directory.string(), std::move(listing)).first;
    }
    if (kept->second.empty()) {         // or can't be listed: under Node, a folder that is a link
        std::error_code error;
        return fs::exists(directory / name, error) ? name : std::string();
    }
    Listing::iterator found = kept->second.find(name);
    return found == kept->second.end() ? std::string() : found->second.count(name) ? name : *found->second.begin();
}

// The real path of the first names, as far as they are there: how many.
static size_t Follow(const Layer &layer, const std::vector<std::string> &names, fs::path &found)
{
    std::error_code error;
    found = layer.mDirectory;
    for (size_t i = 0; i < names.size(); i++) {
        if (!layer.mIsWritable) {
            std::string same = NameIn(found, names[i]);
            if (same.empty())
                return i;
            found /= same;
            continue;
        }
        fs::path next = found / names[i];
        if (!fs::exists(next, error)) {
            // another case: the first by name, if there are several
            std::string same;
            for (fs::directory_iterator at(found, error), end; !error && at != end; at.increment(error)) {
                std::string name = at->path().filename().string();
                if (IsSameName(name, names[i]) && (same.empty() || name < same))
                    same = name;
            }
            if (same.empty())
                return i;
            next = found / same;
        }
        found = next;
    }
    return names.size();
}

static bool Find(const Place &place, fs::path &found, bool *isWritable = NULL)
{
    std::vector<Layer> layers = LayersOf(place.mDrive);
    for (size_t i = 0; i < layers.size(); i++) {
        if (Follow(layers[i], place.mNames, found) == place.mNames.size()) {
            if (isWritable != NULL)
                *isWritable = layers[i].mIsWritable;
            return true;
        }
    }
    return false;
}

static bool IsParentThere(const Place &place)
{
    Place parent = place;
    fs::path found;
    std::error_code error;
    if (parent.mNames.empty())
        return false;
    parent.mNames.pop_back();
    return Find(parent, found) && fs::is_directory(found, error);
}

// Where to write it: in the drive's top layer. The directories it's in are made there if a lower one has them.
static bool FindToWrite(const Place &place, fs::path &found)
{
    std::error_code error;
    std::vector<Layer> layers = LayersOf(place.mDrive);
    if (layers.empty() || !layers[0].mIsWritable || !IsParentThere(place))
        return false;
    size_t there = Follow(layers[0], place.mNames, found);
    for (; there < place.mNames.size(); there++) {
        if (there + 1 < place.mNames.size() && !fs::create_directory(found / place.mNames[there], error))
            return false;
        found /= place.mNames[there];
    }
    return true;
}

// The same for a file that's there already.
static bool FindToChange(const Place &place, fs::path &found)
{
    bool isWritable = false;
    std::error_code error;
    if (!Find(place, found, &isWritable))
        return false;
    if (isWritable)
        return true;
    fs::path from = found;
    if (!FindToWrite(place, found) || !fs::copy_file(from, found, error))
        return false;
    fs::permissions(found, fs::perms::owner_write, fs::perm_options::add, error);
    return true;
}

std::string PlatformFindFile(const char *path)
{
    fs::path found;
    return Find(Parse(path), found) ? found.string() : std::string();
}

std::string PlatformFindFileToWrite(const char *path)
{
    fs::path found;
    return FindToWrite(Parse(path), found) ? found.string() : std::string();
}

static BOOL Fail(DWORD error)
{
    PlatformSetLastError(error);
    return FALSE;
}

static DWORD ErrorOf(int error)
{
    switch (error) {
    case ENOENT: return kErrorFileNotFound;
    case ENOTDIR: return kErrorPathNotFound;
    case EEXIST: return ERROR_FILE_EXISTS;
    case ENOTEMPTY: return kErrorDirectoryNotEmpty;
    case EBADF: return kErrorInvalidHandle;
    default: return kErrorAccessDenied;
    }
}

static BOOL FailNotThere(const Place &place)
{
    return Fail(IsParentThere(place) ? kErrorFileNotFound : kErrorPathNotFound);
}

#ifndef _WIN32                   // whose C library does that
// A file opened as text: its lines end in CR LF, and what reads and writes it
// sees LF alone. A control-Z ends it. The places are those in the text, where
// Windows has the file's, which come out larger.
class TextFile {
public:
    TextFile(FILE *file, bool appends) : mFile(file), mPlace(0), mAppends(appends) {}

    void Load()
    {
        int next;
        while ((next = getc(mFile)) != EOF && next != 0x1a) {
            if (next == '\n' && !mText.empty() && mText.back() == '\r')
                mText.back() = '\n';
            else
                mText += (char)next;
        }
    }

    static ssize_t Read(void *cookie, char *data, size_t size)
    {
        TextFile *self = (TextFile *)cookie;
        size = min(size, self->mText.size() - self->mPlace);
        memcpy(data, self->mText.data() + self->mPlace, size);
        self->mPlace += size;
        return size;
    }

    static ssize_t Write(void *cookie, const char *data, size_t size)
    {
        TextFile *self = (TextFile *)cookie;
        if (self->mAppends)
            self->mPlace = self->mText.size();
        if (self->mPlace == self->mText.size()) {
            self->mText.append(data, size);
            self->Put(data, size);
        } else {
            self->mText.replace(self->mPlace, size, data, size);
            rewind(self->mFile);
            self->Put(self->mText.data(), self->mText.size());
            if (!HostTruncate(fileno(self->mFile), ftello(self->mFile)))
                return 0;
        }
        self->mPlace += size;
        return fflush(self->mFile) == 0 ? size : 0;
    }

    static int Seek(void *cookie, long long *place, int from)
    {
        TextFile *self = (TextFile *)cookie;
        long long to = *place + (from == SEEK_CUR ? self->mPlace : from == SEEK_END ? self->mText.size() : 0);
        if (to < 0 || to > (long long)self->mText.size())
            return -1;
        *place = self->mPlace = to;
        return 0;
    }

    static int Close(void *cookie)
    {
        TextFile *self = (TextFile *)cookie;
        int result = fclose(self->mFile);
        delete self;
        return result;
    }

private:
    void Put(const char *data, size_t size)
    {
        for (size_t i = 0; i < size; i++) {
            if (data[i] == '\n')
                putc('\r', mFile);
            putc(data[i], mFile);
        }
    }

    FILE *mFile;
    std::string mText;
    size_t mPlace;
    bool mAppends;
};
#endif

// the C library's fopen, for src/'s calls of it (msvc.h)
FILE *td_fopen(const char *path, const char *mode)
{
    Place place = Parse(path);
    fs::path found;
    bool isThere = mode[0] == 'r' && strchr(mode, '+') == NULL ? Find(place, found)
        : mode[0] == 'w' || !Find(place, found) ? mode[0] != 'r' && FindToWrite(place, found)
        : FindToChange(place, found);
    if (!isThere) {
        errno = ENOENT;
        FailNotThere(place);
        return NULL;
    }
    FILE *file = (fopen)(found.string().c_str(), mode);
    if (file == NULL) {
        Fail(ErrorOf(errno));
        return NULL;
    }
    if (strchr(mode, 'b') != NULL)
        return file;
#ifdef _WIN32
    return file;
#else
    TextFile *text = new TextFile(file, mode[0] == 'a');
    if (mode[0] == 'r' || (mode[0] == 'a' && strchr(mode, '+') != NULL))
        text->Load();
#ifdef __APPLE__
    return funopen(
        text, [](void *cookie, char *data, int size) { return (int)TextFile::Read(cookie, data, size); },
        [](void *cookie, const char *data, int size) { return (int)TextFile::Write(cookie, data, size); },
        [](void *cookie, fpos_t place, int from) {
            long long to = place;
            return TextFile::Seek(cookie, &to, from) == 0 ? (fpos_t)to : (fpos_t)-1;
        },
        TextFile::Close);
#else
    cookie_io_functions_t calls = { TextFile::Read, TextFile::Write,
                                    [](void *cookie, off64_t *place, int from) {
                                        long long to = *place;
                                        int result = TextFile::Seek(cookie, &to, from);
                                        *place = to;
                                        return result;
                                    },
                                    TextFile::Close };
    return fopencookie(text, mode, calls);
#endif
#endif
}

// --- a file that's open

class FileHandle : public PlatformHandle {
public:
    // isSteady: nobody writes it, so that it can be read by blocks. The archives are asked for four bytes at a time
    FileHandle(int file, bool isSteady) : mFile(file), mIsSteady(isSteady), mPlace(0), mBlockAt(0) {}
    virtual ~FileHandle() { HostClose(mFile); }

    long Read(void *data, size_t size)
    {
        if (!mIsSteady)
            return HostRead(mFile, data, size);
        std::lock_guard<std::mutex> lock(mAccess);
        if (mPlace < mBlockAt || mPlace >= mBlockAt + (long long)mBlock.size()) {
            bool isLarge = size >= kBlock;
            mBlockAt = isLarge ? mPlace : mPlace / (long long)kBlock * kBlock;
            if (HostSeek(mFile, mBlockAt, SEEK_SET) < 0)
                return -1;
            if (isLarge) {
                mBlock.clear();
                long count = HostRead(mFile, data, size);
                mPlace += count > 0 ? count : 0;
                return count;
            }
            mBlock.resize(kBlock);
            long count = HostRead(mFile, mBlock.data(), kBlock);
            mBlock.resize(count > 0 ? count : 0);
            if (count < 0)
                return -1;
            if (mPlace >= mBlockAt + count)
                return 0;
        }
        size = min(size, (size_t)(mBlockAt + mBlock.size() - mPlace));
        memcpy(data, &mBlock[(size_t)(mPlace - mBlockAt)], size);
        mPlace += size;
        return (long)size;
    }

    long long Seek(long long by, int from)
    {
        if (!mIsSteady)
            return HostSeek(mFile, by, from);
        std::lock_guard<std::mutex> lock(mAccess);
        if (from == SEEK_END) {
            HostFileInfo about;
            if (!HostGetInfo(mFile, about))
                return -1;
            by += about.mSize;
        } else if (from == SEEK_CUR)
            by += mPlace;
        if (by < 0) {
            errno = EINVAL;
            return -1;
        }
        return mPlace = by;
    }

    int mFile;

private:
    enum { kBlock = 1 << 16 };

    bool mIsSteady;
    std::mutex mAccess;
    long long mPlace;
    long long mBlockAt;
    std::vector<char> mBlock;
};

static FileHandle *HandleOf(HANDLE handle) { return dynamic_cast<FileHandle *>((PlatformHandle *)handle); }

static int FileOf(HANDLE handle)
{
    FileHandle *file = HandleOf(handle);
    return file != NULL ? file->mFile : -1;
}

HANDLE CreateFile(LPCSTR path, DWORD access, DWORD, void *, DWORD how, DWORD, HANDLE)
{
    Place place = Parse(path);
    fs::path found;
    std::error_code error;
    bool isWritable = true;
    int flags = (access & GENERIC_WRITE ? kHostWrite : 0) | (access & GENERIC_READ ? kHostRead : 0);
    if (how == CREATE_NEW) {
        if (Find(place, found)) {
            Fail(ERROR_FILE_EXISTS);
            return INVALID_HANDLE_VALUE;
        }
        if (!FindToWrite(place, found)) {
            Fail(IsParentThere(place) ? kErrorAccessDenied : kErrorPathNotFound);
            return INVALID_HANDLE_VALUE;
        }
        flags |= kHostCreate;
    } else if (!Find(place, found, &isWritable)) {
        FailNotThere(place);
        return INVALID_HANDLE_VALUE;
    } else if (fs::is_directory(found, error) || (access & GENERIC_WRITE && !FindToChange(place, found))) {
        Fail(kErrorAccessDenied);
        return INVALID_HANDLE_VALUE;
    }
    int file = HostOpen(found.string().c_str(), flags);
    if (file < 0) {
        Fail(ErrorOf(errno));
        return INVALID_HANDLE_VALUE;
    }
    return (PlatformHandle *)new FileHandle(file, !isWritable && !(access & GENERIC_WRITE));
}

BOOL ReadFile(HANDLE handle, void *data, DWORD size, DWORD *done, OVERLAPPED *)
{
    FileHandle *file = HandleOf(handle);
    *done = 0;
    if (file == NULL)
        return Fail(kErrorInvalidHandle);
    while (*done < size) {
        long count = file->Read((char *)data + *done, size - *done);
        if (count < 0)
            return Fail(ErrorOf(errno));
        if (count == 0)
            break;
        *done += (DWORD)count;
    }
    return TRUE;
}

BOOL WriteFile(HANDLE handle, const void *data, DWORD size, DWORD *done, OVERLAPPED *)
{
    *done = 0;
    while (*done < size) {
        long count = HostWrite(FileOf(handle), (const char *)data + *done, size - *done);
        if (count <= 0)
            return Fail(count < 0 ? ErrorOf(errno) : kErrorWrite);
        *done += (DWORD)count;
    }
    return TRUE;
}

DWORD SetFilePointer(HANDLE handle, LONG by, LONG *, DWORD from)
{
    FileHandle *file = HandleOf(handle);
    if (file == NULL) {
        Fail(kErrorInvalidHandle);
        return 0xffffffff;
    }
    long long at = file->Seek(by, from == FILE_BEGIN ? SEEK_SET : from == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    if (at < 0) {
        Fail(errno == EINVAL ? 131 : ErrorOf(errno));       // before the beginning
        return 0xffffffff;
    }
    return (DWORD)at;
}

BOOL SetEndOfFile(HANDLE handle)
{
    int file = FileOf(handle);
    long long at = HostSeek(file, 0, SEEK_CUR);
    return at >= 0 && HostTruncate(file, at) ? TRUE : Fail(ErrorOf(errno));
}

DWORD GetFileSize(HANDLE handle, DWORD *high)
{
    HostFileInfo about;
    if (!HostGetInfo(FileOf(handle), about)) {
        Fail(ErrorOf(errno));
        return 0xffffffff;
    }
    if (high != NULL)
        *high = (DWORD)(about.mSize >> 32);
    return (DWORD)about.mSize;
}

// 100 nanoseconds since 1601
static FILETIME TimeOf(const HostFileInfo &about)
{
    FILETIME out = { (DWORD)about.mWritten, (DWORD)(about.mWritten >> 32) };
    return out;
}

BOOL GetFileTime(HANDLE handle, FILETIME *made, FILETIME *read, FILETIME *written)
{
    HostFileInfo about;
    if (!HostGetInfo(FileOf(handle), about))
        return Fail(ErrorOf(errno));
    if (made != NULL)
        *made = TimeOf(about);
    if (read != NULL)
        *read = TimeOf(about);
    if (written != NULL)
        *written = TimeOf(about);
    return TRUE;
}

LONG CompareFileTime(const FILETIME *a, const FILETIME *b)
{
    unsigned long long first = (unsigned long long)a->dwHighDateTime << 32 | a->dwLowDateTime;
    unsigned long long second = (unsigned long long)b->dwHighDateTime << 32 | b->dwLowDateTime;
    return first < second ? -1 : first > second;
}

// --- by path

static DWORD AttributesOf(const HostFileInfo &about)
{
    if (about.mIsDirectory)
        return FILE_ATTRIBUTE_DIRECTORY;
    return about.mIsWritable ? FILE_ATTRIBUTE_NORMAL : FILE_ATTRIBUTE_READONLY;
}

DWORD GetFileAttributes(LPCSTR path)
{
    WIN32_FILE_ATTRIBUTE_DATA about;
    return GetFileAttributesEx(path, GetFileExInfoStandard, &about) ? about.dwFileAttributes : 0xffffffff;
}

BOOL GetFileAttributesEx(LPCSTR path, GET_FILEEX_INFO_LEVELS, void *data)
{
    WIN32_FILE_ATTRIBUTE_DATA *out = (WIN32_FILE_ATTRIBUTE_DATA *)data;
    Place place = Parse(path);
    fs::path found;
    HostFileInfo about;
    if (!Find(place, found))
        return FailNotThere(place);
    if (!HostGetInfo(found.string().c_str(), about))
        return Fail(ErrorOf(errno));
    out->dwFileAttributes = AttributesOf(about);
    out->ftCreationTime = out->ftLastAccessTime = out->ftLastWriteTime = TimeOf(about);
    out->nFileSizeHigh = (DWORD)(about.mSize >> 32);
    out->nFileSizeLow = (DWORD)about.mSize;
    return TRUE;
}

BOOL SetFileAttributes(LPCSTR path, DWORD attributes)
{
    Place place = Parse(path);
    fs::path found;
    std::error_code error;
    if (!Find(place, found))
        return FailNotThere(place);
    if (!FindToChange(place, found))
        return Fail(kErrorAccessDenied);
    fs::permissions(found, fs::perms::owner_write,
                    attributes & FILE_ATTRIBUTE_READONLY ? fs::perm_options::remove : fs::perm_options::add, error);
    return error ? Fail(ErrorOf(error.value())) : TRUE;
}

BOOL CopyFile(LPCSTR from, LPCSTR to, BOOL keep)
{
    Place source = Parse(from);
    Place target = Parse(to);
    fs::path sourcePath;
    fs::path targetPath;
    std::error_code error;
    if (!Find(source, sourcePath))
        return FailNotThere(source);
    if (keep && Find(target, targetPath))
        return Fail(ERROR_FILE_EXISTS);
    if (!FindToWrite(target, targetPath))
        return Fail(IsParentThere(target) ? kErrorAccessDenied : kErrorPathNotFound);
    if (!fs::copy_file(sourcePath, targetPath, fs::copy_options::overwrite_existing, error))
        return Fail(ErrorOf(error.value()));
    return TRUE;
}

// Replaces a file that's there, whatever the flags say: nobody asks for the other
BOOL MoveFileEx(LPCSTR from, LPCSTR to, DWORD)
{
    Place source = Parse(from);
    Place target = Parse(to);
    fs::path sourcePath;
    fs::path targetPath;
    bool isWritable = false;
    std::error_code error;
    if (!Find(source, sourcePath, &isWritable))
        return FailNotThere(source);
    if (!isWritable || !FindToWrite(target, targetPath))
        return Fail(kErrorAccessDenied);
    fs::rename(sourcePath, targetPath, error);
    return error ? Fail(ErrorOf(error.value())) : TRUE;
}

BOOL DeleteFile(LPCSTR path)
{
    Place place = Parse(path);
    fs::path found;
    bool isWritable = false;
    std::error_code error;
    if (!Find(place, found, &isWritable))
        return FailNotThere(place);
    if (!isWritable || fs::is_directory(found, error))
        return Fail(kErrorAccessDenied);
    return fs::remove(found, error) ? TRUE : Fail(ErrorOf(error.value()));
}

BOOL CreateDirectory(LPCSTR path, void *)
{
    Place place = Parse(path);
    fs::path found;
    std::error_code error;
    if (Find(place, found))
        return Fail(ERROR_ALREADY_EXISTS);
    if (!FindToWrite(place, found))
        return Fail(IsParentThere(place) ? kErrorAccessDenied : kErrorPathNotFound);
    return fs::create_directory(found, error) ? TRUE : Fail(ErrorOf(error.value()));
}

BOOL RemoveDirectory(LPCSTR path)
{
    Place place = Parse(path);
    fs::path found;
    bool isWritable = false;
    std::error_code error;
    if (!Find(place, found, &isWritable))
        return FailNotThere(place);
    if (!isWritable || place.mNames.empty() || !fs::is_directory(found, error))
        return Fail(kErrorAccessDenied);
    return fs::remove(found, error) ? TRUE : Fail(ErrorOf(error.value()));
}

// Without the last backslash, which Windows has only here: FSInitialize puts one behind it.
DWORD GetCurrentDirectory(DWORD size, LPSTR path)
{
    if (size > 2)
        strcpy(path, "C:");
    return 2;
}

// T: is there from the first time it's asked for
DWORD GetTempPath(DWORD size, LPSTR path)
{
    if (LayersOf('T').empty()) {
        std::error_code error;
        fs::path directory = fs::temp_directory_path(error);
        if (error)
            return Fail(kErrorPathNotFound);
        PlatformMount('T', directory.string(), true);
    }
    if (size > 3)
        strcpy(path, "T:\\");
    return 3;
}

UINT GetTempFileName(LPCSTR directory, LPCSTR prefix, UINT number, LPSTR path)
{
    static UINT sNumber = HostGetProcess();
    for (int tries = 0; tries < 65536; tries++) {
        UINT unique = number != 0 ? number : __atomic_add_fetch(&sNumber, 1, __ATOMIC_RELAXED) & 0xffff;
        size_t length = strlen(directory);
        const char *separator = length != 0 && directory[length - 1] != '\\' ? "\\" : "";
        snprintf(path, MAX_PATH, "%s%s%.3s%X.tmp", directory, separator, prefix, unique);
        if (number != 0)
            return unique;
        if (unique == 0)
            continue;
        HANDLE file = CreateFile(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
            return unique;
        }
        if (GetLastError() != ERROR_FILE_EXISTS)
            break;
    }
    return 0;
}

// --- searches

struct Search {
    std::vector<WIN32_FIND_DATA> mFound;
    size_t mNext;
};

static bool IsMatch(const char *pattern, const char *name)
{
    for (; *pattern != 0; pattern++, name++) {
        if (*pattern == '*') {
            for (;; name++) {
                if (IsMatch(pattern + 1, name))
                    return true;
                if (*name == 0)
                    return false;
            }
        }
        if (*name == 0 || (*pattern != '?' && Upper(*pattern) != Upper(*name)))
            return false;
    }
    return *name == 0;
}

static bool Describe(const fs::path &file, const std::string &name, WIN32_FIND_DATA &out)
{
    HostFileInfo about;
    if (name.size() >= MAX_PATH || !HostGetInfo(file.string().c_str(), about))
        return false;
    memset(&out, 0, sizeof(out));
    out.dwFileAttributes = AttributesOf(about);
    out.ftCreationTime = out.ftLastAccessTime = out.ftLastWriteTime = TimeOf(about);
    out.nFileSizeHigh = (DWORD)(about.mSize >> 32);
    out.nFileSizeLow = (DWORD)about.mSize;
    strcpy(out.cFileName, name.c_str());
    return true;
}

HANDLE FindFirstFile(LPCSTR path, WIN32_FIND_DATA *out)
{
    Place place = Parse(path);
    Search *search = new Search;
    search->mNext = 0;
    WIN32_FIND_DATA one;
    if (place.mNames.empty()) {
        // the drive itself: there's no such thing to find
    } else if (place.mNames.back().find_first_of("*?") == std::string::npos) {
        fs::path found;
        if (Find(place, found) && Describe(found, found.filename().string(), one))
            search->mFound.push_back(one);
    } else {
        std::string pattern = place.mNames.back();
        if (pattern == "*.*")
            pattern = "*";          // names without a dot, too
        place.mNames.pop_back();
        // as Windows' file system has them: by name, each once, with the directory and the one above it
        std::map<std::string, fs::path, bool (*)(const std::string &, const std::string &)> names(IsNameBefore);
        std::vector<Layer> layers = LayersOf(place.mDrive);
        for (size_t i = 0; i < layers.size(); i++) {
            fs::path directory;
            std::error_code error;
            if (Follow(layers[i], place.mNames, directory) != place.mNames.size())
                continue;
            if (!place.mNames.empty() && pattern == "*") {
                names.insert(std::make_pair(".", directory));
                names.insert(std::make_pair("..", directory));
            }
            for (fs::directory_iterator at(directory, error), end; !error && at != end; at.increment(error)) {
                std::string name = at->path().filename().string();
                if (IsMatch(pattern.c_str(), name.c_str()))
                    names.insert(std::make_pair(name, at->path()));
            }
        }
        for (std::map<std::string, fs::path>::iterator at = names.begin(); at != names.end(); ++at) {
            if (Describe(at->second, at->first, one))
                search->mFound.push_back(one);
        }
    }
    if (!FindNextFile(search, out)) {
        delete search;
        Fail(kErrorFileNotFound);
        return INVALID_HANDLE_VALUE;
    }
    return search;
}

BOOL FindNextFile(HANDLE handle, WIN32_FIND_DATA *out)
{
    Search *search = (Search *)handle;
    if (search->mNext == search->mFound.size())
        return Fail(ERROR_NO_MORE_FILES);
    *out = search->mFound[search->mNext++];
    return TRUE;
}

BOOL FindClose(HANDLE handle)
{
    if (handle == NULL || handle == INVALID_HANDLE_VALUE)
        return Fail(kErrorInvalidHandle);
    delete (Search *)handle;
    return TRUE;
}

// --- a file as memory

// a view of all of the file, which stays when the mapping or the file is closed
class MappingHandle : public PlatformHandle {
public:
    MappingHandle(FileHandle *file, size_t size) : mView(HostMap(file->mFile, size)), mSize(size) {}
    virtual ~MappingHandle()
    {
        if (mView != NULL)
            HostUnmap(mView, mSize);
    }

    const void *mView;              // until it's given away
    size_t mSize;
};

static std::map<const void *, size_t> &Views() { static std::map<const void *, size_t> &made = *new std::map<const void *, size_t>; return made; }

HANDLE CreateFileMapping(HANDLE handle, void *, DWORD, DWORD, DWORD, LPCSTR)
{
    HostFileInfo about;
    FileHandle *file = dynamic_cast<FileHandle *>((PlatformHandle *)handle);
    if (file == NULL || !HostGetInfo(file->mFile, about) || about.mSize == 0) {
        Fail(kErrorInvalidParameter);
        return NULL;
    }
    return (PlatformHandle *)new MappingHandle(file, (size_t)about.mSize);
}

void *MapViewOfFile(HANDLE handle, DWORD, DWORD, DWORD, DWORD)
{
    MappingHandle *mapping = dynamic_cast<MappingHandle *>((PlatformHandle *)handle);
    void *view = mapping != NULL ? (void *)mapping->mView : NULL;
    if (view == NULL) {
        Fail(kErrorInvalidParameter);
        return NULL;
    }
    mapping->mView = NULL;
    std::lock_guard<std::mutex> lock(TheLock());
    Views()[view] = mapping->mSize;
    return view;
}

BOOL UnmapViewOfFile(const void *view)
{
    std::lock_guard<std::mutex> lock(TheLock());
    std::map<const void *, size_t>::iterator found = Views().find(view);
    if (found == Views().end())
        return Fail(kErrorInvalidParameter);
    HostUnmap(view, found->second);
    Views().erase(found);
    return TRUE;
}
