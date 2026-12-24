#include "FSBasicFile.h"

#include "../common/Platform.h"
#include "ErrorSystem.h"

FSBasicFile::FSBasicFile()
    : mVolume((U32)256), mDirectory((U32)256), mFile((U32)256)
{
    mVersion = 0;
    mIsOpen = false;
    mFileAccess = kfsaRead;
}

FSBasicFile::FSBasicFile(const FSBasicFile &other)
{
    mVolume = other.mVolume;
    mDirectory = other.mDirectory;
    mFile = other.mFile;
    mVersion = 0;
    mIsOpen = false;
    mFileAccess = kfsaRead;
}

S32 FSBasicFile::Delete()
{
    S32 result = keseOK;
    UString path((U32)MAX_PATH);
    if (!mIsOpen) {
        if (mFile.GetLength() + mDirectory.GetLength() + mVolume.GetLength() <= MAX_PATH) {
            path = mVolume + mDirectory + mFile;
            if (!DeleteFile(path)) {
                result = kErrorNative;
                ESRecordNativeError(GetLastError());
            }
        } else
            result = kErrorPathTooLong;
    } else
        result = kErrorIsOpen;
    return result;
}

const UString &FSBasicFile::GetFile() const { return mFile; }

void FSBasicFile::GetFile(UString &file) const { file = mFile; }

const UString &FSBasicFile::GetDirectory() const { return mDirectory; }

void FSBasicFile::GetDirectory(UString &directory) const { directory = mDirectory; }

bool FSBasicFile::GetIsOpen() const { return mIsOpen; }

U32 FSBasicFile::GetVersion() const { return mVersion; }

const UString &FSBasicFile::GetVolume() const { return mVolume; }

void FSBasicFile::GetVolume(UString &volume) const { volume = mVolume; }

void FSBasicFile::SetDirectory(const UString &directory) { mDirectory = directory; }

void FSBasicFile::SetFile(const UString &file) { mFile = file; }

void FSBasicFile::SetVolume(const UString &volume) { mVolume = volume; }
