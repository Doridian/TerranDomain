#include "FSMemoryFile.h"

#include "UDataCompression.h"
#include "UWideString.h"

#include <string.h>

FSMemoryFile::FSMemoryFile(U32 increment, bool doubles, U32 count)
{
    mTemporaryFileName = "";
    if (increment == 0)
        increment = 1;
    mIncrement = increment;
    mDoubles = doubles;
    mAllocatedEnd = NULL;
    mStart = NULL;
    mAllocatedSize = 0;
    mData = NULL;
    mEnd = NULL;
    mPosition = NULL;
    IncreaseFileSize(increment * count);
    if (mData != NULL)
        mIsOpen = true;
}

FSMemoryFile::FSMemoryFile(unsigned char *data, U32 size, U32 increment, bool doubles)
{
    mTemporaryFileName = "";
    if (increment == 0)
        increment = 1;
    mIncrement = increment;
    mDoubles = doubles;
    mData = data;
    mAllocatedSize = size;
    mIsOpen = true;
    mStart = mData;
    mAllocatedEnd = mStart + mAllocatedSize;
    mEnd = mAllocatedEnd;
    mPosition = mStart;
}

FSMemoryFile::~FSMemoryFile()
{
    Close();
    if (mData != NULL)
        delete[] mData;
}

S32 FSMemoryFile::Close()
{
    S32 result = keseOK;
    if (mIsOpen)
        mIsOpen = false;
    else
        result = kErrorNotOpen;
    if (mStream != NULL) {
        fclose(mStream);
#ifdef PORT
        mStream = NULL;         // the next Close closes it again, which only VC6's library takes
#endif
        if (mTemporaryFileName.GetLength() > 0)
            DeleteFile(mTemporaryFileName);
    }
    return result;
}

S32 FSMemoryFile::Compact()
{
    S32 result = keseOK;
    if (mIsOpen) {
        if (mData != NULL) {
            if (mAllocatedEnd > mEnd) {
                U32 size = mEnd - mStart;
                unsigned char *data = new unsigned char[size];
                mAllocatedEnd = data + size;
                mStart = data;
                mPosition = data;
                mEnd = data + size;
                memcpy(data, mData, size);
                delete[] mData;
                mData = data;
                mAllocatedSize = size;
            } else
                mPosition = mStart;
        } else
            result = kErrorFailed;
    } else
        result = kErrorNotOpen;
    return result;
}

S32 FSMemoryFile::Compress(U32 level, U32 &size)
{
    U32 length;
    size = 0;
    S32 result = Compact();
    if (result == keseOK) {
        result = GetLength(length);
        if (result == keseOK) {
            if (length > 12) {
                U32 compressedSize;
                UDataCompression *compression = new UDataCompression;
                U32 bufferSize = length;
                char *compressed = new char[bufferSize];
                result = compression->Compress((const char *)GetData(), length, compressed, bufferSize, compressedSize, level);
                if (result == keseOK) {
                    delete[] mData;
                    mData = new unsigned char[compressedSize];
                    mStart = mData;
                    mPosition = mData;
                    mEnd = mData + compressedSize;
                    mAllocatedEnd = mData + compressedSize;
                    mAllocatedSize = compressedSize;
                    memcpy(mData, compressed, compressedSize);
                    Close();
                    size = compressedSize;
                    result = keseOK;
                } else if (result == kErrorDoesNotFit) {
                    Close();
                    GetLength(size);
                    result = keseOK;
                }
                delete[] compressed;
                delete compression;
            } else {
                Close();
                GetLength(size);
            }
        }
    }
    return result;
}

S32 FSMemoryFile::Copy(const UString &destination, bool failIfExists, bool)
{
    S32 result = keseOK;
    FILE *file;
    if (failIfExists) {
        file = fopen(destination, "r");
        if (file != NULL) {
            result = kErrorAlreadyDone;
            goto done;
        }
    }
    file = fopen(destination, "wb");
    if (file != NULL) {
        result = Compact();
        if (result == keseOK) {
            mPosition = mStart;
            for (U32 i = 0; i < mAllocatedSize; i++) {
                fwrite(mPosition, 1, 1, file);
                mPosition++;
            }
        }
    } else
        result = kErrorNative;
done:
    mPosition = mStart;
    if (file != NULL)
        fclose(file);
    return result;
}

S32 FSMemoryFile::Decompress(U32 &size)
{
    U32 length;
    size = 0;
    UDataCompression *compression = new UDataCompression;
    S32 result = GetLength(length);
    if (result == keseOK) {
        if (compression->GetIsCompressed((const char *)GetData(), length)) {
            U32 dataSize;
            result = compression->GetDecompressedSize((const char *)GetData(), length, dataSize);
            if (result == keseOK) {
                U32 written;
                unsigned char *data = new unsigned char[dataSize];
                result = compression->Decompress((const char *)GetData(), length, (char *)data, dataSize, written);
                if (result == keseOK) {
                    result = dataSize == written ? keseOK : kErrorFailed;
                    if (result == keseOK) {
                        delete[] mData;
                        mData = data;
                        mStart = data;
                        mPosition = data;
                        mEnd = dataSize + data;
                        mAllocatedEnd = dataSize + data;
                        mAllocatedSize = dataSize;
                        Close();
                        size = dataSize;
                        result = keseOK;
                    } else
                        delete[] data;
                }
            }
        } else
            GetLength(size);
    }
    delete compression;
    return result;
}

S32 FSMemoryFile::Delete()
{
    if (mData != NULL)
        delete[] mData;
    mData = NULL;
    mStart = NULL;
    mPosition = NULL;
    mAllocatedEnd = NULL;
    mEnd = NULL;
    mAllocatedSize = 0;
    mIsOpen = false;
    return keseOK;
}

S32 FSMemoryFile::FOpen(char *mode)
{
    S32 result;
    char prefix[] = "EE_";
    char directory[MAX_PATH];
    char name[MAX_PATH];
    mIsOpen = true;
    if (GetTempPath(256, directory) != 0 && GetTempFileName(directory, prefix, 0, name) != 0) {
        mTemporaryFileName = UWideString(name);
        mStream = fopen(mTemporaryFileName, "w+b");
        if (mStream != NULL) {
            result = Compact();
            if (result == keseOK) {
                mPosition = mStart;
                for (U32 i = 0; i < mAllocatedSize; i++) {
                    fwrite(mPosition, 1, 1, mStream);
                    mPosition++;
                }
            }
            fclose(mStream);
            mStream = fopen(mTemporaryFileName, mode);
            if (mStream == NULL) {
                mIsOpen = false;
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else {
            mTemporaryFileName = "";
            mIsOpen = false;
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else {
        result = kErrorNative;
        ESRecordNativeError(GetLastError());
    }
    return result;
}

S32 FSMemoryFile::GetLength(U32 &length) const
{
    length = mEnd - mStart;
    return keseOK;
}

S32 FSMemoryFile::GetPosition(S32 &position) const
{
    if (mIsOpen && mData != NULL)
        position = mPosition - mStart;
    else
        position = -1;
    return keseOK;
}

void FSMemoryFile::IncreaseFileSize(U32 increment)
{
    U32 size = mAllocatedSize + increment;
    unsigned char *data = new unsigned char[size];
    mPosition += data - mStart;
    mEnd += data - mStart;
    mStart = data;
    mAllocatedEnd = data + size;
    if (mData != NULL) {
        memcpy(data, mData, mAllocatedSize);
        delete[] mData;
    }
    mAllocatedSize = size;
    mData = data;
}

S32 FSMemoryFile::Load(FSFile &file, U32 size)
{
    S32 result;
    U32 read = 0;
    if (mData != NULL)
        Delete();
    mData = new unsigned char[size];
    if (mData != NULL) {
        result = file.Read(mData, size, read);
        if (result == keseOK) {
            mStart = mData;
            mPosition = mData;
            mIsOpen = true;
            mAllocatedSize = size;
            mEnd = mData + size;
            mAllocatedEnd = mData + size;
        } else
            Delete();
    } else {
        Delete();
        result = kErrorFailed;
    }
    return result;
}

S32 FSMemoryFile::Load(FSFile &file)
{
    U32 size = 0;
    S32 result = file.Read(size);
    if (result == keseOK)
        result = Load(file, size);
    return result;
}

S32 FSMemoryFile::Open(U32)
{
    S32 result = keseOK;
    if (!mIsOpen) {
        if (mData != NULL) {
            mIsOpen = true;
            SetPosition(0, kFSFromStart, false);
        } else {
            mAllocatedSize = 0;
            mPosition = NULL;
            mStart = NULL;
            mEnd = NULL;
            mAllocatedEnd = NULL;
            IncreaseFileSize(mIncrement);
            if (mData != NULL)
                mIsOpen = true;
            else
                result = kErrorFailed;
        }
    }
    return result;
}

S32 FSMemoryFile::Read(unsigned char *data, U32 size, U32 &read)
{
    S32 result = kErrorNotOpen;
    if (mData != NULL) {
        if (mPosition + size <= mEnd) {
            memcpy(data, mPosition, size);
            mPosition += size;
            read = size;
            result = keseOK;
        } else {
            read = 0;
            result = kErrorEndOfFile;
#ifdef PORT
            mHasReadPastEnd = true;
#endif
        }
    }
    return result;
}

S32 FSMemoryFile::Read(char *data, U32 size, U32 &read) { return Read((unsigned char *)data, size, read); }

#define READ_VALUE(type) \
    S32 FSMemoryFile::Read(type &value) \
    { \
        U32 read; \
        return Read((unsigned char *)&value, sizeof(value), read); \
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

S32 FSMemoryFile::Save(FSFile &file, U32 size)
{
    U32 written;
    return file.Write(GetData(), size, written);
}

S32 FSMemoryFile::Save(FSFile &file)
{
    U32 size = 0;
    Compact();
    GetLength(size);
    file.Write(size);
    return Save(file, size);
}

S32 FSMemoryFile::SetPosition(S32 offset, U32 origin, bool)
{
    S32 result = keseOK;
    if (offset >= 0) {
        switch (origin) {
        case kFSFromStart:
            if (offset <= mEnd - mStart) {
                mPosition = mStart + offset;
                if (mPosition > mEnd)
                    mEnd = mPosition;
            } else
                result = kErrorOutOfRange;
            break;
        case kFSFromEnd:
            if (offset <= mEnd - mStart)
                mPosition = mEnd - offset;
            else
                result = kErrorOutOfRange;
            break;
        case kFSFromCurrent:
            if (mPosition + offset <= mEnd) {
                mPosition += offset;
                if (mPosition > mEnd)
                    mEnd = mPosition;
            } else
                result = kErrorOutOfRange;
            break;
        default:
            result = kErrorFailed;
            break;
        }
    } else
        result = kErrorOutOfRange;
    return result;
}

S32 FSMemoryFile::Write(const unsigned char *data, U32 size, U32 &written)
{
    S32 result;
    if (mData != NULL && mIsOpen) {
        if (size + mPosition > mAllocatedEnd) {
            U32 increment;
            if (mDoubles) {
                increment = mAllocatedSize;
                if (increment < size)
                    increment = size * 2;
            } else {
                increment = mIncrement;
                if (increment < size)
                    increment += size;
            }
            IncreaseFileSize(increment);
        }
        memcpy(mPosition, data, size);
        mPosition += size;
        if (mPosition > mEnd)
            mEnd = mPosition;
        written = size;
        result = keseOK;
    } else {
        written = 0;
        result = kErrorNotOpen;
    }
    return result;
}

S32 FSMemoryFile::Write(const char *data, U32 size, U32 &written) { return Write((const unsigned char *)data, size, written); }

#define WRITE_VALUE(type) \
    S32 FSMemoryFile::Write(const type &value) \
    { \
        U32 written; \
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
