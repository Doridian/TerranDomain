#include "EEPSaveGameHeader.h"

#ifdef PORT
#include "../common/Edition.h"
#endif
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/FSMemoryFile.h"

const U32 EEPSaveGameHeader::DAT_0082c90c = 0;
#ifdef PORT
const U32 &EEPSaveGameHeader::DAT_0082c910 = kSaveVersion;
#else
const U32 EEPSaveGameHeader::DAT_0082c910 = 231;
#endif

UString EEPSaveGameHeader::DAT_009199e8("EEPSaveGameHeader-MajorVersion");
UString EEPSaveGameHeader::DAT_009199d0("EEPSaveGameHeader-MinorVersion");
UString EEPSaveGameHeader::DAT_009199c0("EEPSaveGameHeader-NumChunks");
UString EEPSaveGameHeader::DAT_009199b0("EEPSaveGameHeader-ChunkID");
UString EEPSaveGameHeader::DAT_009199a0("EEPSaveGameHeader-CompressionType");

EEPSaveGameHeader::EEPSaveGameHeader()
{
    mName = "Load game name";
    mDescription = "Load game description";
    mMajor = 0;
    mMinor = 1;
    mPlayTime = 0;
    mPlayerCount = 3;
    mFileID = 0;
}

S32 EEPSaveGameHeader::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result = FUN_0053f496(file);
    if (result == keseOK)
        result = FUN_0053f4ec(file);
    return result;
}

// Games from before version 0.197 aren't read any more
S32 EEPSaveGameHeader::FUN_0053f496(FSFile *file)
{
    S32 result = mName.Load(*file);
    if (result == keseOK)
        result = mDescription.Load(*file);
    if (result == keseOK)
        result = file->Read(mMajor);
    if (result == keseOK)
        result = file->Read(mMinor);
    if (result == keseOK && mMajor <= 0 && mMinor < 197)
        result = 9;
    return result;
}

S32 EEPSaveGameHeader::FUN_0053f4ec(FSFile *file)
{
    S32 result;
    S32 count = 0;
    S32 chunk = 0;
    U32 tag = 0;

    result = mPlayers.Load(*file);
    if (result == keseOK)
        result = mDate.Load(*file);
    if (result == keseOK)
        result = file->Read(mPlayTime);
    if (result == keseOK)
        result = mOptions.FUN_0052501a(mMajor, mMinor, *file);
    if (result == keseOK)
        result = file->Read((U32 &)mPlayerCount);
    if (result == keseOK) {
        mChunks.clear();
        result = file->Read(count);
        if (result == keseOK) {
            for (S32 i = 0; i < count && result == keseOK; i++) {
                result = file->Read(tag);
                if (result == keseOK) {
                    chunk = tag;
                    mChunks.push_back(chunk);
                }
            }
        }
        if (result == keseOK)
            result = mMedia.FUN_005b56ca(mMajor, mMinor, file);
        if (result == keseOK)
            result = file->Read(mFileID);
    }
    return result;
}

S32 EEPSaveGameHeader::FUN_0053f60a(FSFile *file)
{
    FSMemoryFile memory(1000, true, 1);

    S32 result = file->Open(kfsaRead);
    if (result == keseOK) {
        result = memory.Load(*file);
        if (result == keseOK) {
            file->Close();
            result = Load(mMajor, mMinor, &memory);
            memory.Close();
        }
    }
    return result;
}

S32 EEPSaveGameHeader::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result = FUN_0053f69d(file);
    if (result == keseOK)
        result = FUN_0053f6e6(file);
    return result;
}

S32 EEPSaveGameHeader::FUN_0053f69d(FSFile *file)
{
    S32 result = mName.Save(*file);
    if (result == keseOK)
        result = mDescription.Save(*file);
    if (result == keseOK)
        result = file->Write(mMajor);
    if (result == keseOK)
        result = file->Write(mMinor);
    return result;
}

S32 EEPSaveGameHeader::FUN_0053f6e6(FSFile *file)
{
    S32 result = mPlayers.Save(*file);
    if (result == keseOK)
        result = mDate.Save(*file);
    if (result == keseOK)
        result = file->Write(mPlayTime);
    if (result == keseOK)
        result = mOptions.FUN_00525538(*file);
    if (result == keseOK)
        result = file->Write((U32 &)mPlayerCount);
    if (result == keseOK) {
        S32 count = mChunks.size();
        result = file->Write(count);
    }
    if (result == keseOK) {
        for (std::vector<S32>::iterator i = mChunks.begin(); i != mChunks.end() && result == keseOK; ++i) {
            U32 tag = *i;
            result = file->Write(tag);
        }
    }
    if (result == keseOK)
        result = mMedia.FUN_005b571e(mMajor, mMinor, file);
    if (result == keseOK)
        result = file->Write(mFileID);
    return result;
}
