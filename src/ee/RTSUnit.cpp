#include "RTSUnit.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "RTSMap.h"

#define VERIFY_AT(line, condition) \
    ES_VERIFY_AT("C:\\sssi development\\RTS Engine\\Units\\RTSUnit.cpp", line, condition)

const UString RTSUnit::sUnitIDStringID("RTSUnit-UnitID");
const UString RTSUnit::sTileXStringID("RTSUnit-TileX");
const UString RTSUnit::sTileYStringID("RTSUnit-TileY");
const UString RTSUnit::sSpecificDataStringID("RTSUnit-Specific-Data");

RTSUnit::RTSUnit()
{
    FUN_00628cdd();
    mIsValid = false;
    mUnknown2a = true;
}

RTSUnit::~RTSUnit()
{
    VERIFY_AT(62, this->mIsValid == false);
    delete mLink;
}

void RTSUnit::FUN_00628b8e()
{
    VERIFY_AT(80, this->mIsValid == true);
    FUN_00628e06();
    if (mLink != NULL)
        FUN_00628e29();
    mIsValid = false;
}

void RTSUnit::FUN_00628bc6()
{
    VERIFY_AT(119, this->mIsValid == false);
    delete mLink;
    mLink = NULL;
    mUnknown2a = true;
}

void RTSUnit::FUN_00628bf7(UWideString &text)
{
    UWideString line;

    sprintf(line, "uid %d, at %d,%d:", mUnitID & 0xffffff, mTileX, mTileY);
    text += line;
}

void RTSUnit::FUN_00628c45(UWideString &text)
{
    UWideString line;

    sprintf(line, "UnitID:%d\nTile:(%d,%d)\n", mUnitID & 0xffffff, mTileX, mTileY);
    text += line;
}

U32 RTSUnit::FUN_00628c93()
{
    return (((mUnitID << 4) + mTileY) << 4) + mTileX;
}

void RTSUnit::FUN_00628ca3(S32 isOnTile)
{
    FUN_00628cdd();
    mIsValid = true;
    mUnknown2a = false;
    if (!isOnTile)
        mLink = NULL;
    else
        mLink = new RTSUnitLink;
}

void RTSUnit::FUN_00628cdd()
{
    mLink = NULL;
    mTile = NULL;
    mTileX = kOffTheMap;
    mTileY = kOffTheMap;
    mUnitID = (U32)-1;
    mNext = NULL;
    mPrevious = NULL;
    mPlayer = NULL;
    mIsQueuedForDeletion = false;
    mUnknown29 = false;
    mIsValid = false;
    mUnknown2a = false;
}

void RTSUnit::FUN_00628d0a(RTSUnit *previous)
{
    FUN_00628e06();
    if (previous != NULL) {
        mNext = previous->mNext;
        previous->mNext = this;
        if (mNext != NULL)
            mNext->mPrevious = this;
    }
    mPrevious = previous;
}

void RTSUnit::FUN_00628d34(RTSUnit *previous)
{
    RTSDummyUnit *head;

    FUN_00628e29();
    head = dynamic_cast<RTSDummyUnit *>(previous);
    if (head != NULL) {
        mLink->mNext = head->mFirst;
        mLink->mPrevious = previous;
        head->mFirst = this;
    } else {
        mLink->mNext = previous->mLink->mNext;
        mLink->mPrevious = previous;
        previous->mLink->mNext = this;
    }
    if (mLink->mNext != NULL)
        mLink->mNext->mLink->mPrevious = this;
}

void RTSUnit::FUN_00628d98()
{
    Dereference();
}

S32 RTSUnit::FUN_00628d9e(U32, U32, FSFile &file)
{
    S32 result;

    result = file.Read(mTileX);
    if (result == keseOK) {
        result = file.Read(mTileY);
        if (result == keseOK) {
            result = file.Read(mUnitID);
            if (result == keseOK) {
                result = file.Read(mIsQueuedForDeletion);
                if (result == keseOK) {
                    result = file.Read(mUnknown29);
                    mUnknown29 = false;
                    if (result == keseOK)
                        result = file.Read(mIsValid);
                }
            }
        }
    }
    return result;
}

void RTSUnit::FUN_00628e06()
{
    if (mNext != NULL)
        mNext->mPrevious = mPrevious;
    if (mPrevious != NULL)
        mPrevious->mNext = mNext;
    mNext = NULL;
    mPrevious = NULL;
}

void RTSUnit::FUN_00628e29()
{
    RTSDummyUnit *head;

    if (mLink->mNext != NULL)
        mLink->mNext->mLink->mPrevious = mLink->mPrevious;
    if (mLink->mPrevious != NULL) {
        head = dynamic_cast<RTSDummyUnit *>(mLink->mPrevious);
        if (head != NULL)
            head->mFirst = mLink->mNext;
        else
            mLink->mPrevious->mLink->mNext = mLink->mNext;
    }
    mLink->mNext = NULL;
    mLink->mPrevious = NULL;
}

S32 RTSUnit::FUN_00628e89(U32, U32)
{
    return keseOK;
}

S32 RTSUnit::FUN_00628e8e(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    bool unused;

    if (major == 0 && minor <= 6) {
        result = file.Write(mUnitID);
        if (result == keseOK) {
            result = file.Write(mTileX);
            if (result == keseOK)
                result = file.Write(mTileY);
        }
    } else {
        result = file.Write(mTileX);
        if (result == keseOK) {
            result = file.Write(mTileY);
            if (result == keseOK) {
                result = file.Write(mUnitID);
                if (result == keseOK) {
                    result = file.Write(mIsQueuedForDeletion);
                    if (result == keseOK) {
                        unused = false;
                        result = file.Write(unused);
                        if (result == keseOK)
                            result = file.Write(mIsValid);
                    }
                }
            }
        }
    }
    return result;
}

void RTSUnit::FUN_00628f47(RTSMap *map)
{
    RTSTile *tile;

    if (mTileX != kOffTheMap && mTileY != kOffTheMap) {
        tile = map->GetTile(mTileX, mTileY);
        if (tile == NULL) {
            mTileX = kOffTheMap;
            mTileY = kOffTheMap;
        }
        mTile = tile;
    } else
        mTile = NULL;
}

void RTSUnit::FUN_00628f9a()
{
    FUN_00628cdd();
    mIsValid = false;
}

// the same code as others, which the linker folds
void RTSUnit::FUN_006163f3(RTSUnit *)
{
}

void RTSUnit::FUN_006048ab(RTSUnit *)
{
}
