#include "FSDebugFile.h"

#include "../common/Platform.h"

#include <string.h>

FSDebugFile::FSDebugFile(FSFile *delegate)
{
    mDelegate = delegate;
    mStream = NULL;
    mWritesText = false;
    mReadsText = false;
}

FSDebugFile::~FSDebugFile()
{
    if (mIsOpen == true)
        Close();
}

S32 FSDebugFile::Close()
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (fclose(mStream) == 0) {
            mStream = NULL;
            mIsOpen = false;
            if (mDelegate != NULL)
                mDelegate->Close();
        } else {
            result = kErrorNative;
            ESRecordNativeError(GetLastError());
        }
    } else
        result = kErrorNotOpen;
    return result;
}

S32 FSDebugFile::Copy(const UString &, bool, bool) { return kErrorNotSupported; }

S32 FSDebugFile::Open(U32 access)
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    UString mode;
    mIsOpen = true;
    mFileAccess = access;
    if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
        if (access != kfsaRead && access != kfsaWrite) {
            mIsOpen = false;
            result = kErrorFailed;
        } else {
            if (access == kfsaRead)
                mode = "rt";
            else
                mode = "wt";
            path = mVolume + mDirectory + mFile;
            mStream = fopen(path, mode);
            if (mStream == NULL) {
                mIsOpen = false;
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            } else if (strrchr(mode, 'w') != NULL && strrchr(mode, 't') != NULL)
                mWritesText = true;
            else if (strrchr(mode, 'r') != NULL && strrchr(mode, 't') != NULL)
                mReadsText = true;
        }
    } else {
        mIsOpen = false;
        result = kErrorPathTooLong;
    }
    return result;
}

bool FSDebugFile::IsDirectory() const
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

void FSDebugFile::PopIndentHint()
{
    if (mStream != NULL && mWritesText) {
        if ((S32)mIndent.GetLength() >= 2) {
            UString shorter = mIndent.GetSubstring(0, mIndent.GetLength() - 2);
            mIndent = shorter;
        }
    }
}

void FSDebugFile::PushIndentHint()
{
    if (mStream != NULL && mWritesText)
        mIndent += UString("  ");
}

S32 FSDebugFile::ReadText(unsigned char *data, U32 size, U32 &read)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        read = fread(data, 1, size, mStream);
        if (read != size)
            result = kErrorPathTooLong;
    } else {
        result = kErrorNotOpen;
        read = 0;
    }
    return result;
}

S32 FSDebugFile::ReadText(char *data, U32 size, U32 &read)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        read = fread(data, 1, size, mStream);
        if (read != size)
            result = kErrorPathTooLong;
    } else {
        result = kErrorNotOpen;
        read = 0;
    }
    return result;
}

S32 FSDebugFile::ReadText(U32 &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %u ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(S32 &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %d ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(unsigned short &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %hu ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(short &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %hd ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(unsigned char &value)
{
    S32 result = keseOK;
    unsigned char number;           // the format is an int's: it writes past it
    if (fscanf(mStream, " %u ", &number) != 1)
        result = kErrorFailed;
    else
        value = number;
    return result;
}

S32 FSDebugFile::ReadText(signed char &value)
{
    S32 result = keseOK;
    int number = 0;
    if (fscanf(mStream, " %d ", &number) != 1)
        result = kErrorFailed;
    else
        value = (signed char)number;
    return result;
}

S32 FSDebugFile::ReadText(float &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %f ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(double &value)
{
    S32 result = keseOK;
    if (fscanf(mStream, " %lf ", &value) != 1)
        result = kErrorFailed;
    return result;
}

S32 FSDebugFile::ReadText(bool &value)
{
    S32 result = keseOK;
    int number = 0;
    if (fscanf(mStream, " %d ", &number) != 1)
        result = kErrorFailed;
    else if (number == 0)
        value = false;
    else if (number == 1)
        value = true;
    return result;
}

S32 FSDebugFile::Read(unsigned char *data, U32 size, U32 &read) { return mDelegate->Read(data, size, read); }
S32 FSDebugFile::Read(char *data, U32 size, U32 &read) { return mDelegate->Read(data, size, read); }
S32 FSDebugFile::Read(U32 &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(S32 &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(unsigned short &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(short &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(unsigned char &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(signed char &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(float &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(double &value) { return mDelegate->Read(value); }
S32 FSDebugFile::Read(bool &value) { return mDelegate->Read(value); }

// The delegate's value is the one that counts.
#define READ_INFO(type) \
    S32 FSDebugFile::ReadInfo(UString &name, type &value) \
    { \
        S32 result = ReadPossibleInfoString(name); \
        if (result == keseOK) { \
            result = ReadText(value); \
            if (result == keseOK && mDelegate != NULL) \
                result = Read(value); \
        } \
        return result; \
    }

READ_INFO(U32)
READ_INFO(S32)
READ_INFO(unsigned short)
READ_INFO(short)
READ_INFO(unsigned char)
READ_INFO(signed char)
READ_INFO(float)
READ_INFO(double)
READ_INFO(bool)

void FSDebugFile::SetDelegate(FSFile *delegate) { mDelegate = delegate; }

// Never says how much it wrote: the last argument stays as it was.
S32 FSDebugFile::WriteText(const unsigned char *data, U32 size, U32 &)
{
    S32 result = keseOK;
    if (mIsOpen == true) {
        if (fwrite(data, 1, size, mStream) != size)
            result = kErrorPathTooLong;
    } else
        result = kErrorNotOpen;
    return result;
}

#define WRITE_TEXT(type, format) \
    S32 FSDebugFile::WriteText(const type &value) \
    { \
        S32 result = keseOK; \
        if (mIsOpen == true) { \
            if (fprintf(mStream, format, value) <= 0) \
                result = kErrorNative; \
        } else \
            result = kErrorNotOpen; \
        return result; \
    }

WRITE_TEXT(U32, " %u ")
WRITE_TEXT(S32, " %d ")
WRITE_TEXT(unsigned short, " %u ")
WRITE_TEXT(short, " %d ")
WRITE_TEXT(unsigned char, " %u ")
WRITE_TEXT(signed char, " %d ")
WRITE_TEXT(float, " %f ")
WRITE_TEXT(double, " %lf ")
WRITE_TEXT(bool, " %d ")

S32 FSDebugFile::Write(const unsigned char *data, U32 size, U32 &written) { return mDelegate->Write(data, size, written); }
S32 FSDebugFile::Write(const char *data, U32 size, U32 &written) { return mDelegate->Write(data, size, written); }
S32 FSDebugFile::Write(const U32 &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const S32 &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const unsigned short &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const short &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const unsigned char &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const signed char &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const float &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const double &value) { return mDelegate->Write(value); }
S32 FSDebugFile::Write(const bool &value) { return mDelegate->Write(value); }

#define WRITE_INFO(type) \
    S32 FSDebugFile::WriteInfo(const UString &name, const type &value) \
    { \
        S32 result = WritePossibleInfoString(name); \
        if (result == keseOK) { \
            result = WriteText(value); \
            if (result == keseOK && mDelegate != NULL) \
                result = Write(value); \
        } \
        return result; \
    }

WRITE_INFO(U32)
WRITE_INFO(S32)
WRITE_INFO(unsigned short)
WRITE_INFO(short)
WRITE_INFO(unsigned char)
WRITE_INFO(signed char)
WRITE_INFO(float)
WRITE_INFO(double)
WRITE_INFO(bool)

S32 FSDebugFile::ReadPossibleInfoString(UString &name)
{
    S32 result = keseOK;
    if (mStream != NULL && mReadsText) {
        char text[256];
        memset(text, 0, sizeof(text));
        if (fscanf(mStream, "\n%255[^:]:", text) <= 0)
            result = kErrorNative;
        else
            name = text;
    }
    return result;
}

S32 FSDebugFile::ReadPossibleEOL()
{
    S32 result = keseOK;
    if (mStream != NULL && mReadsText) {
        if (fscanf(mStream, "\r\n", NULL) <= 0)
            result = kErrorNative;
    }
    return result;
}

S32 FSDebugFile::WritePossibleInfoString(const UString &name)
{
    S32 result = keseOK;
    if (mStream != NULL && mWritesText) {
        if (fprintf(mStream, "\n%s%s: ", (const char *)mIndent, (const char *)name) <= 0)
            result = kErrorNative;
    }
    return result;
}

S32 FSDebugFile::WritePossibleEOL()
{
    S32 result = keseOK;
    if (mStream != NULL && mWritesText) {
        if (fprintf(mStream, "\n", NULL) <= 0)
            result = kErrorNative;
    }
    return result;
}
