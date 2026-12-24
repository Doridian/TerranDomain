#include "FSFileSpec.h"

#include "ErrorSystem.h"
#include "FileSystem.h"

FSFileSpec::FSFileSpec()
{
    mVolume = gStartupVolume;
    mDirectory = gStartupDirectory;
    mFileHandle = NULL;
    mStream = NULL;
    mIsOpen = false;
    mFileAccess = kfsaRead;
}

FSFileSpec::FSFileSpec(const FSFileSpec &other)
    : FSBasicFile(other), mFileHandle(NULL), mStream(NULL)
{
}

FSFileSpec::FSFileSpec(const UString &path)
{
    UString separator("\\");
    if (path.GetLength() > 2) {
        mVolume = path.GetSubstring(0, 2);
        if (path[(int)(path.GetLength() - 1)] == '\\') {
            mDirectory = path.GetSubstring(2, path.GetLength() - 2);
            mFile = "\0";
        } else {
            U32 last = path.FindBackwards(separator, (U32)-1);
            if (last != path.GetLength()) {
                mDirectory = path.GetSubstring(2, last - 1);
                mFile = path.GetSubstring(last + 1, path.GetLength() - last - 1);
            } else {
                mVolume = gStartupVolume;
                mDirectory = gStartupDirectory;
            }
        }
    } else {
        mVolume = gStartupVolume;
        mDirectory = gStartupDirectory;
    }
    mFileHandle = NULL;
    mStream = NULL;
    mIsOpen = false;
    mFileAccess = kfsaRead;
}

FSFileSpec::~FSFileSpec()
{
    if (mIsOpen == true)
        Close();
    else if (mFileHandle != NULL)
        CloseSearchHandle();
}

FSFileSpec &FSFileSpec::operator=(const FSFileSpec &other)
{
    mVolume = other.mVolume;
    mDirectory = other.mDirectory;
    mFile = other.mFile;
    mFileHandle = NULL;
    mStream = NULL;
    mIsOpen = false;
    mFileAccess = kfsaRead;
    return *this;
}

bool FSFileSpec::operator<(FSFileSpec &other)
{
    bool opened = false;
    bool openedOther = false;
    bool older = true;
    if (mFileHandle == NULL) {
        if (Open(kfsaRead) == keseOK)
            opened = true;
    }
    if (other.mFileHandle == NULL) {
        if (other.Open(kfsaRead) == keseOK)
            openedOther = true;
    }
    if (mFileHandle != NULL && other.mFileHandle != NULL) {
        FILETIME time;
        FILETIME otherTime;
        GetFileTime(mFileHandle, NULL, NULL, &time);
        GetFileTime(other.mFileHandle, NULL, NULL, &otherTime);
        older = CompareFileTime(&time, &otherTime) < 0;
    }
    if (opened == true)
        Close();
    if (openedOther == true)
        other.Close();
    return older;
}

S32 FSFileSpec::Create()
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory + mFile;
        mFileHandle = CreateFile(path, 0, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (mFileHandle != INVALID_HANDLE_VALUE) {
            CloseHandle(mFileHandle);
            mFileHandle = NULL;
        } else {
            mFileHandle = NULL;
            if (GetLastError() == ERROR_FILE_EXISTS)
                result = kErrorAlreadyDone;
            else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        }
    } else
        result = kErrorPathTooLong;
    return result;
}

S32 FSFileSpec::CreateDirectory()
{
    UString path((U32)MAX_PATH);
    S32 result = keseOK;
    if (mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory;
        if (!::CreateDirectory(path, NULL)) {
            if (GetLastError() == ERROR_ALREADY_EXISTS)
                result = kErrorAlreadyDone;
            else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        }
    } else
        result = kErrorPathTooLong;
    return result;
}

S32 FSFileSpec::Close()
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            if (CloseHandle(mFileHandle)) {
                mFileHandle = NULL;
                mIsOpen = false;
            } else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else {
            if (fclose(mStream) == 0) {
                mStream = NULL;
                mIsOpen = false;
            } else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        }
    }
    return result;
}

S32 FSFileSpec::Copy(const UString &destination, bool failIfExists, bool keepReadOnly)
{
    UString path;
    S32 result = keseOK;
    path = mVolume + mDirectory + mFile;
    if (CopyFile(path, destination, failIfExists)) {
        if (!keepReadOnly) {
            DWORD attributes = GetFileAttributes(path);
            if (attributes != 0xffffffff)
                SetFileAttributes(destination, attributes & ~FILE_ATTRIBUTE_READONLY);
        }
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}

S32 FSFileSpec::DeleteDirectory()
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    if (mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        if (mDirectory != "\\") {
            path = mVolume + mDirectory;
            if (!RemoveDirectory(path)) {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorPathTooLong;
    return result;
}

S32 FSFileSpec::FOpen(char *mode)
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    mIsOpen = true;
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory + mFile;
        mStream = fopen(path, mode);
        if (mStream == NULL) {
            mIsOpen = false;
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else {
        mIsOpen = false;
        result = kErrorPathTooLong;
    }
    return result;
}

S32 FSFileSpec::GetFirstFile(const UString &pattern, FSFileSpec &file)
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    UString self(".");
    UString parent("..");
    WIN32_FIND_DATA found = { 0 };
    if (IsDirectory() == true) {
        path = mVolume + mDirectory + pattern;
        FSFileSpec place(path);
        mFileHandle = FindFirstFile(path, &found);
        if (mFileHandle != INVALID_HANDLE_VALUE) {
            if (!(self == found.cFileName) && !(parent == found.cFileName)) {
                if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) > 0) {
                    file.mVolume = place.mVolume;
                    file.mDirectory = place.mDirectory + found.cFileName;
                    file.mDirectory += "\\";
                    file.mFile = "\0";
                } else {
                    file.mVolume = place.mVolume;
                    file.mDirectory = place.mDirectory;
                    file.mFile = found.cFileName;
                }
                file.mFileHandle = NULL;
                file.mStream = NULL;
                file.mIsOpen = false;
                file.mFileAccess = kfsaRead;
            } else
                result = GetNextFile(file);
        } else {
            mFileHandle = NULL;
            result = kErrorNotFound;
        }
    } else
        result = kErrorFailed;
    return result;
}

S32 FSFileSpec::GetLength(U32 &length) const
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            DWORD size = GetFileSize(mFileHandle, NULL);
            if (size != 0xffffffff)
                length = size;
            else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

S32 FSFileSpec::GetLengthFromClosedFile(U32 &length)
{
    U32 size = 0;
    if (Open(kfsaRead) == keseOK) {
        GetLength(size);
        Close();
        length = size;
    }
    return keseOK;
}

S32 FSFileSpec::GetNextFile(FSFileSpec &file)
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    UString self(".");
    UString parent("..");
    WIN32_FIND_DATA found = { 0 };
    if (IsDirectory() == true && mFileHandle != NULL) {
        if (FindNextFile(mFileHandle, &found)) {
            if (!(self == found.cFileName) && !(parent == found.cFileName)) {
                if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) > 0) {
                    file.mVolume = mVolume;
                    file.mDirectory = mDirectory + found.cFileName;
                    file.mDirectory += "\\";
                    file.mFile = "\0";
                } else {
                    file.mVolume = mVolume;
                    file.mDirectory = mDirectory;
                    file.mFile = found.cFileName;
                }
                file.mIsOpen = false;
                file.mFileHandle = NULL;
                file.mStream = NULL;
                file.mFileAccess = kfsaRead;
            } else
                result = GetNextFile(file);
        } else {
            FindClose(mFileHandle);
            DWORD error = GetLastError();
            mFileHandle = NULL;
            if (error == ERROR_NO_MORE_FILES)
                result = kErrorNoMoreFiles;
            else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        }
    } else
        result = kErrorFailed;
    return result;
}

void FSFileSpec::GetParentDirectory(FSFileSpec &parent) const
{
    UString separator("\\");
    if (mDirectory == "\\") {
        parent.mVolume = mVolume;
        parent.mDirectory = mDirectory;
        parent.mFile = "\0";
        parent.mFileHandle = NULL;
        parent.mStream = NULL;
        parent.mIsOpen = false;
        parent.mFileAccess = kfsaRead;
    } else {
        U32 last = mDirectory.FindBackwards(separator, mDirectory.GetLength() - 2);
        parent.mVolume = mVolume;
        parent.mDirectory = mDirectory.GetSubstring(0, last + 1);
        parent.mFile = "\0";
        parent.mFileHandle = NULL;
        parent.mStream = NULL;
        parent.mIsOpen = false;
        parent.mFileAccess = kfsaRead;
    }
}

S32 FSFileSpec::GetPosition(S32 &position) const
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            DWORD at = SetFilePointer(mFileHandle, 0, NULL, FILE_CURRENT);
            if (at != 0xffffffff)
                position = at;
            else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

bool FSFileSpec::IsDirectory() const
{
    UString path((U32)MAX_PATH);
    bool result = true;
    if (mFile.GetLength() == 0 && mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory;
        DWORD attributes = GetFileAttributes(path);
        if (attributes == 0xffffffff || !(attributes & FILE_ATTRIBUTE_DIRECTORY))
            result = false;
    } else
        result = false;
    return result;
}

S32 FSFileSpec::Lock()
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory + mFile;
        DWORD attributes = GetFileAttributes(path);
        if (attributes != 0xffffffff) {
            if (!(attributes & FILE_ATTRIBUTE_READONLY)) {
                if (!SetFileAttributes(path, FILE_ATTRIBUTE_READONLY)) {
                    result = kErrorNative;
                    ESRecordNativeError(GetLastError());
                }
            } else
                result = kErrorAlreadyDone;
        } else {
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else
        result = kErrorPathTooLong;
    return result;
}

S32 FSFileSpec::Open(U32 access)
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    mIsOpen = true;
    mFileAccess = access;
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        DWORD native;
        if (access == kfsaRead)
            native = GENERIC_READ;
        else if (access == kfsaWrite || access == kFSAppend)
            native = GENERIC_WRITE;
        else
            native = GENERIC_READ | GENERIC_WRITE;
        path = mVolume + mDirectory + mFile;
        mFileHandle = CreateFile(path, native, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                                 FILE_FLAG_SEQUENTIAL_SCAN, NULL);
        if (mFileHandle != INVALID_HANDLE_VALUE) {
            if (access & kFSAppend) {
                if (SetFilePointer(mFileHandle, 0, NULL, FILE_END) == 0xffffffff) {
                    CloseHandle(mFileHandle);
                    mFileHandle = NULL;
                    mIsOpen = false;
                    result = kErrorNative;
                    ESRecordNativeError(GetLastError());
                }
            }
        } else {
            mFileHandle = NULL;
            mIsOpen = false;
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else {
        mIsOpen = false;
        result = kErrorPathTooLong;
    }
    return result;
}

S32 FSFileSpec::Read(unsigned char *data, U32 size, U32 &read)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            if (mFileAccess & kfsaRead) {
                BOOL done = ReadFile(mFileHandle, data, size, &read, NULL);
                if (read == 0) {
                    if (done == TRUE)
                        result = kErrorEndOfFile;
                    else {
                        result = kErrorNative;
                        ESRecordNativeError(GetLastError());
                    }
                }
            } else
                result = kErrorNotReadable;
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

#define READ_VALUE(type) \
    S32 FSFileSpec::Read(type &value) \
    { \
        U32 read = 0; \
        S32 result = Read((unsigned char *)&value, sizeof(value), read); \
        if (read != sizeof(value) && result == keseOK) \
            result = kErrorFailed; \
        return result; \
    }

READ_VALUE(U32)
READ_VALUE(S32)
READ_VALUE(unsigned short)
READ_VALUE(short)
READ_VALUE(unsigned char)
READ_VALUE(signed char)
READ_VALUE(float)
READ_VALUE(double)
READ_VALUE(bool)

S32 FSFileSpec::SetLength(U32 &length, bool)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            if (!(mFileAccess & (kfsaWrite | kFSAppend)))
                result = kErrorNotWritable;
            else if (SetFilePointer(mFileHandle, length, NULL, FILE_BEGIN) == 0xffffffff
                     || !SetEndOfFile(mFileHandle)) {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

S32 FSFileSpec::SetPosition(S32 offset, U32 origin, bool)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            DWORD size = GetFileSize(mFileHandle, NULL);
            if (size != 0xffffffff) {
                DWORD method;
                if (origin == kFSFromStart)
                    method = FILE_BEGIN;
                else if (origin == kFSFromCurrent)
                    method = FILE_CURRENT;
                else
                    method = FILE_END;
                DWORD at = SetFilePointer(mFileHandle, 0, NULL, method);
                if (at != 0xffffffff) {
                    // the last test is never true, so nobody gets past the end, a writer neither
                    if (at + offset <= size || (mFileAccess | kfsaRead) == 0) {
                        if (SetFilePointer(mFileHandle, offset, NULL, method) == 0xffffffff) {
                            result = kErrorNative;
                            ESRecordNativeError(GetLastError());
                        }
                    } else
                        result = kErrorOutOfRange;
                } else {
                    result = kErrorNative;
                    ESRecordNativeError(GetLastError());
                }
            } else {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

S32 FSFileSpec::Unlock()
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        path = mVolume + mDirectory + mFile;
        DWORD attributes = GetFileAttributes(path);
        if (attributes != 0xffffffff) {
            if ((attributes & FILE_ATTRIBUTE_READONLY) > 0) {
                if (!SetFileAttributes(path, FILE_ATTRIBUTE_NORMAL)) {
                    result = kErrorNative;
                    ESRecordNativeError(GetLastError());
                }
            } else
                result = kErrorAlreadyDone;
        } else {
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else
        result = kErrorPathTooLong;
    return result;
}

S32 FSFileSpec::Write(const unsigned char *data, U32 size, U32 &written)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (mFileHandle != NULL) {
            if (!(mFileAccess & (kfsaWrite | kFSAppend)))
                result = kErrorNotWritable;
            else if (!WriteFile(mFileHandle, data, size, &written, NULL) || written != size) {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

#define WRITE_VALUE(type) \
    S32 FSFileSpec::Write(const type &value) \
    { \
        U32 written = 0; \
        return Write((const unsigned char *)&value, sizeof(value), written); \
    }

WRITE_VALUE(U32)
WRITE_VALUE(S32)
WRITE_VALUE(unsigned short)
WRITE_VALUE(short)
WRITE_VALUE(unsigned char)
WRITE_VALUE(signed char)
WRITE_VALUE(float)
WRITE_VALUE(double)
WRITE_VALUE(bool)
