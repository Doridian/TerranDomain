#include "RTSPlayer.h"

#include "../lle/ESChecksum.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "RTSUnit.h"

const UString RTSPlayer::sSaveVisMapStringID("RTSPlayer-SaveVisMap");
const UString RTSPlayer::sUniqueIDStringID("RTSPlayer-UniqueID");
const UString RTSPlayer::sPlayerNumberStringID("RTSPlayer-PlayerNumber");
const UString RTSPlayer::sUnitCountStringID("RTSPlayer-UnitCount");
const UString RTSPlayer::sHashBucketLengthStringID("RTSPlayer-HashBucketLength");
const UString RTSPlayer::sObserverModeStringID("RTSPlayer-ObserverMode");

RTSPlayer::RTSPlayer()
    : mColor(1.0f, 1.0f, 1.0f), mDarkColor(1.0f, 1.0f, 1.0f)
{
    FUN_0055fb2c();
}

RTSPlayer::RTSPlayer(const UWideString &name, U32 number)
    : mColor(1.0f, 1.0f, 1.0f), mDarkColor(1.0f, 1.0f, 1.0f)
{
    FUN_0055fb2c();
    mName = name;
    mPlayerNumber = number;
    mUnknown466 = mPlayerNumber != 0;
}

RTSPlayer::~RTSPlayer()
{
}

void RTSPlayer::FUN_0055f8bb(bool keepIDs, bool letGo)
{
    for (U32 i = 0; i < mWaiting.size(); i++)
        FUN_0055f8fb(mWaiting[i], keepIDs);
    if (letGo)
        FUN_0055fa26();
}

void RTSPlayer::FUN_0055f8fb(RTSUnit *unit, bool keepID)
{
    if (!keepID) {
        unit->mUnitID = (mPlayerNumber << 24) + mUniqueID;
        mUniqueID = (mUniqueID + 1) & 0xffffff;
        if (unit->mLink != NULL)
            unit->FUN_005f3467();
    }
    FUN_0055fb66(unit);
}

void RTSPlayer::FUN_0055f947()
{
    RTSUnit *unit;
    U32 bucket;

    for (U32 i = 0; i < mToDelete.size(); i++) {
        unit = mToDelete[i];
        bucket = unit->mUnitID % kUnitHashSize;
        if (unit->mLink != NULL && mUnknown466)
            unit->FUN_005f34b5();
        FUN_00559db2(unit);
        if (mFirstUnit == unit)
            mFirstUnit = unit->mNext;
        if (mLastUnit == unit)
            mLastUnit = unit->mPrevious;
        mHash[bucket].mCount--;
        if (mHash[bucket].mCount > 0 && mHash[bucket].mFirst == unit)
            mHash[bucket].mFirst = unit->mNext;
        else if (mHash[bucket].mCount == 0)
            mHash[bucket].mFirst = NULL;
        unit->FUN_00628e06();
        FUN_00555eb1(unit);
        mUnitCount--;
        unit->FUN_00628b8e();
        unit->FUN_004fcad3();
    }
    FUN_00559515();
    mToDelete.clear();
}

void RTSPlayer::FUN_0055fa26()
{
    for (U32 i = 0; i < mWaiting.size(); i++)
        mWaiting[i]->FUN_004fcad3();
    mWaiting.clear();
}

void RTSPlayer::FUN_0055fa5c(ESChecksum &checksum)
{
    U32 value = mUnitCount + mPlayerNumber * 10 + mUniqueID;

    mName.GetChecksum(checksum);
    checksum.AddChecksum("RTSPlayer-HashChecksum", 0);
    checksum.AddChecksum("RTSPlayer", value);
}

RTSUnit *RTSPlayer::FUN_0055fad7(U32 index)
{
    RTSUnit *unit = NULL;

    if (index < mWaiting.size())
        unit = mWaiting[index];
    return unit;
}

RTSUnit *RTSPlayer::FUN_0055fafb(U32 id)
{
    RTSUnit *found = NULL;
    U32 count = mHash[id % kUnitHashSize].mCount;
    RTSUnit *unit = mHash[id % kUnitHashSize].mFirst;

    for (U32 i = 0; i < count; i++) {
        if (unit->mUnitID == id) {
            found = unit;
            break;
        }
        unit = unit->mNext;
    }
    return found;
}

void RTSPlayer::FUN_0055fb2c()
{
    mFirstUnit = NULL;
    mLastUnit = NULL;
    mUniqueID = 0;
    mPlayerNumber = 0;
    mUnitCount = 0;
    mUnknown464 = -1;
    mUnknown465 = false;
    mUnknown466 = false;
    mUnknown467 = false;
}

void RTSPlayer::FUN_0055fb66(RTSUnit *unit)
{
    U32 id = unit->mUnitID;
    U32 bucket;

    unit->Reference();
    unit->mPlayer = this;
    mUnitCount++;
    bucket = id % kUnitHashSize;
    if (mFirstUnit == NULL) {
        unit->FUN_00628d0a(NULL);
        mFirstUnit = unit;
        mLastUnit = unit;
        mHash[bucket].mFirst = unit;
        mHash[bucket].mCount = 1;
    } else if (mHash[bucket].mCount == 0) {
        unit->FUN_00628d0a(mLastUnit);
        mLastUnit = unit;
        mHash[bucket].mFirst = unit;
        mHash[bucket].mCount = 1;
    } else {
        unit->FUN_00628d0a(mHash[bucket].mFirst);
        if (unit->mNext == NULL)
            mLastUnit = unit;
        mHash[bucket].mCount++;
    }
}

S32 RTSPlayer::FUN_0055fc01(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    U32 loaded = 0;
    U32 inBucket = 0;
    S32 result;

    result = file.Read(mUnknown466);
    if (result == keseOK) {
        result = file.Read(mUnknown465);
        if (result == keseOK) {
            if (major == 0 && minor <= 207)
                mUnknown465 = false;
            result = file.Read(mUniqueID);
            if (result == keseOK) {
                result = file.Read(mPlayerNumber);
                if (result == keseOK) {
                    result = mColor.Load(file);
                    if (result == keseOK) {
                        mDarkColor.SetRed(mColor.GetRed() * 0.6f);
                        mDarkColor.SetGreen(mColor.GetGreen() * 0.6f);
                        mDarkColor.SetBlue(mColor.GetBlue() * 0.6f);
                        result = mName.Load(file);
                        if (result == keseOK) {
                            result = file.Read(count);
                            if (result == keseOK) {
                                for (U32 i = 0; i < kUnitHashSize && result == keseOK; i++) {
                                    result = file.Read(inBucket);
                                    if (result == keseOK) {
                                        for (U32 j = 0; j < inBucket && result == keseOK; j++) {
                                            result = FUN_00558cdd(major, minor, file);
                                            if (result == keseOK)
                                                loaded++;
                                        }
                                    }
                                }
                                FUN_0055f8bb(true, false);
                                if (result == keseOK)
                                    result = file.Read(mUnknown467);
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

void RTSPlayer::FUN_0055fd76(RTSUnit *unit, bool again)
{
    if (!unit->mIsQueuedForDeletion || again) {
        unit->mIsQueuedForDeletion = true;
        mToDelete.push_back(unit);
    }
}

S32 RTSPlayer::FUN_0055fd9b(U32 major, U32 minor)
{
    for (RTSUnit *unit = mFirstUnit; unit != NULL; unit = unit->mNext)
        unit->FUN_00628e89(major, minor);
    return keseOK;
}

S32 RTSPlayer::FUN_0055fdc0(U32 major, U32 minor, FSFile &file)
{
    S32 result;

    result = file.Write(mUnknown466);
    if (result == keseOK) {
        result = file.Write(mUnknown465);
        if (result == keseOK) {
            result = file.Write(mUniqueID);
            if (result == keseOK) {
                result = file.Write(mPlayerNumber);
                if (result == keseOK) {
                    result = mColor.Save(file);
                    if (result == keseOK) {
                        result = mName.Save(file);
                        if (result == keseOK) {
                            result = file.Write(mUnitCount);
                            if (result == keseOK) {
                                result = FUN_0055fe79(major, minor, file);
                                if (result == keseOK)
                                    result = file.Write(mUnknown467);
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

// Loading puts a unit second in its bucket, so all but the first are written
// from the last back.
S32 RTSPlayer::FUN_0055fe79(U32 major, U32 minor, FSFile &file)
{
    U32 saved = 0;
    S32 result;
    RTSUnit *unit;
    U32 count;
    U32 written;

    for (S32 i = 0; i < kUnitHashSize; i++) {
        count = mHash[i].mCount;
        result = file.Write(count);
        written = 0;
        if (result != keseOK)
            break;
        unit = mHash[i].mFirst;
        if (unit != NULL) {
            result = FUN_0055b25c(unit, major, minor, file);
            written = 1;
            for (U32 j = 0; j < count - 1; j++)
                unit = unit->mNext;
            if (count - 1 > 0) {
                U32 k = 0;

                do {
                    result = FUN_0055b25c(unit, major, minor, file);
                    written++;
                    unit = unit->mPrevious;
                    k++;
                } while (k < count - 1);
            }
            if (result != keseOK)
                break;
        }
        saved += written;
    }
    return result;
}

void RTSPlayer::FUN_005592bf()
{
}

void RTSPlayer::FUN_00526b3a(const GEColor &color)
{
    mColor = color;
    mDarkColor.SetRed(color.GetRed() * 0.6f);
    mDarkColor.SetGreen(color.GetGreen() * 0.6f);
    mDarkColor.SetBlue(color.GetBlue() * 0.6f);
}
