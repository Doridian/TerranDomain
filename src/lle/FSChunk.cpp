#include "FSChunk.h"

#include "FSPersistentList.h"

const UString FSChunk::sChunkSizeStringID("FSChunk-ChunkSize");
const UString FSChunk::sMajorVersionStringID("FSChunk-MajorVersion");
const UString FSChunk::sMinorVersionStringID("FSChunk-MinorVersion");
const UString FSChunk::sTagStringID("FSChunk-TagID");
FSDebugFile *FSChunk::sDebugFile = NULL;

FSChunk::FSChunk()
{
    mData = NULL;
    mTagID = 0;
    mChunkSize = 0;
    mMajorVersion = 0;
    mMinorVersion = 0;
    mIsRead = false;
    mIsHeaderRead = false;
    mIsLoaded = false;
}

FSChunk::~FSChunk()
{
    delete mData;
    mData = NULL;
}

FSFile *FSChunk::BuildFileToUse()
{
    FSFile *file = mData;
    if (sDebugFile != NULL) {
        sDebugFile->SetDelegate(file);
        file = sDebugFile;
    }
    return file;
}

void FSChunk::ClearDebugFile()
{
    if (sDebugFile != NULL) {
        sDebugFile->SetDelegate(NULL);
        sDebugFile = NULL;
    }
}

bool FSChunk::GetChunkSize(U32 &size) const
{
    bool result = false;
    if (mIsHeaderRead) {
        size = mChunkSize;
        result = true;
    }
    return result;
}

S32 FSChunk::LoadChunkFromFile(FSFile &file)
{
    S32 result = keseOK;
    U32 size = 0;
    if (!mIsHeaderRead)
        result = LoadChunkHeader(file);
    if (result == keseOK && mData == NULL) {
        mData = new FSMemoryFile(mChunkSize, false);
        result = mData->Load(file, mChunkSize);
        if (result == keseOK) {
            result = mData->Decompress(size);
            if (result == keseOK) {
                mIsLoaded = true;
                mIsRead = true;
                mChunkSize = size;
            }
        }
    }
    return result;
}

S32 FSChunk::LoadPersistentFromChunk(FSPersistent *&persistent)
{
    S32 result;
    if (mData != NULL) {
        persistent = FSPersistentList::Instance()->CreateDefaultPersistent(mTagID);
        if (persistent != NULL) {
            FSFile *file = BuildFileToUse();
            result = persistent->Load(mMajorVersion, mMinorVersion, file);
#ifdef PORT
            if (result == keseOK && mData->HasReadPastEnd())
                result = kErrorEndOfFile;
#endif
        } else
            result = kErrorNotFound;
    } else
        result = kErrorAlreadyDone;
    return result;
}

S32 FSChunk::LoadChunkHeader(FSFile &file)
{
    S32 result = file.Read(mMajorVersion);
    if (result == keseOK) {
        result = file.Read(mMinorVersion);
        if (result == keseOK) {
            result = file.Read(mTagID);
            if (result == keseOK) {
                result = file.Read(mChunkSize);
                mIsHeaderRead = true;
                if (result == keseOK)
                    result = mChunkSize < 0x80000000 ? keseOK : kErrorFailed;
            }
        }
    }
    return result;
}

S32 FSChunk::SaveChunkHeader(FSFile &file)
{
    S32 result = file.Write(mMajorVersion);
    if (result == keseOK) {
        result = file.Write(mMinorVersion);
        if (result == keseOK) {
            result = file.Write(mTagID);
            if (result == keseOK)
                result = file.Write(mChunkSize);
        }
    }
    return result;
}

S32 FSChunk::SaveChunkToFile(FSFile &file)
{
    S32 result = SaveChunkHeader(file);
    if (result == keseOK)
        result = mData->Save(file, mChunkSize);
    return result;
}

S32 FSChunk::SavePersistentToChunk(U32 majorVersion, U32 minorVersion, FSPersistent *persistent)
{
    U32 size = 0;
    if (mData == NULL) {
        mData = new FSMemoryFile;
        FSFile *file = BuildFileToUse();
        if (persistent->Save(majorVersion, minorVersion, file) == keseOK) {
            mData->Compress(4096, size);
            mMajorVersion = majorVersion;
            mMinorVersion = minorVersion;
            mTagID = persistent->GetTagID();
            mChunkSize = size;
        }
#ifdef PORT
        else
            return kErrorFailed;            // the original says that all is well
#endif
    }
    return keseOK;
}

void FSChunk::SetDebugFile(FSDebugFile *file) { sDebugFile = file; }

S32 FSChunk::SkipChunk(FSFile &file)
{
    S32 result = keseOK;
    U32 read = 0;
    if (!mIsHeaderRead)
        result = LoadChunkHeader(file);
    if (result == keseOK && !mIsRead) {
        unsigned char *data = new unsigned char[mChunkSize];
        result = file.Read(data, mChunkSize, read);
        delete[] data;
        mIsRead = true;
    }
    return result;
}
