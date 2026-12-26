// "Scenario Manager\EESMObject.cpp" by the order of .text; the name is the class's.
#include "EESMObject.h"

#include "../lle/FSFile.h"
#include "../lle/UResourceFile.h"
#include "EEScenarioManager.h"
#include "EESMCondition.h"
#include "EESMPlaces.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

const U32 kNameNoObject = 13001;        // a string of Language.dll (our name)

EESMObject::EESMObject()
{
    gResource->GetString(kNameNoObject, mName);
    mUnits.clear();
    mPlayers = 7;
    mUnknown60 = 7;
    mType = 0;
    mDbObject = 0;
    mInArea = 0;
    mIsNear = 0;
    mInRange = 0;
    mUnknown74 = 0;
    mUnknown78 = 0;
    mUnknown7c = 0;
    mArea = 0;
    mDistance = 0;
    mAmongObject = 0;
    mNearObject = 0;
    mProperty = 0;
    mRangeFrom = 0;
    mRangeTo = 0;
    mUnknown58 = 0;
    mUnknown5c = 0;
    mInPercent = false;
    mID = 0;
    mUnknown80 = true;
    mCountFrom = 1;
    mCountTo = 1;
    mUnknown81 = true;
}

EESMObject::~EESMObject()
{
}

S32 EESMObject::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count = 0;
    U32 unit = 0;

    result = mName.Load(*file);
    if (result == keseOK)
        result = file->Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = file->Read(unit);
            if (result != keseOK)
                return result;
            mUnits.push_back(unit);
        }
    }
    if (result == keseOK)
        result = file->Read(mUnknown80);
    if (result == keseOK)
        result = file->Read(mPlayers);
    if (result == keseOK)
        result = file->Read(mType);
    if (result == keseOK)
        result = file->Read(mDbObject);
    if (result == keseOK)
        result = file->Read(mAmongObject);
    if (result == keseOK)
        result = file->Read(mCountFrom);
    if (result == keseOK)
        result = file->Read(mCountTo);
    if (result == keseOK)
        result = file->Read(mUnknown81);
    if (result == keseOK)
        result = file->Read(mInArea);
    if (result == keseOK)
        result = file->Read(mIsNear);
    if (result == keseOK)
        result = file->Read(mInRange);
    if (result == keseOK)
        result = file->Read(mUnknown74);
    if (result == keseOK)
        result = file->Read(mUnknown78);
    if (result == keseOK)
        result = file->Read(mUnknown7c);
    if (result == keseOK)
        result = file->Read(mArea);
    if (result == keseOK)
        result = file->Read(mDistance);
    if (result == keseOK)
        result = file->Read(mNearObject);
    if (result == keseOK)
        result = file->Read(mProperty);
    // three properties came into the middle
    if (result == keseOK && major <= 0 && minor < 205) {
        if (mProperty > 16)
            mProperty += 3;
    }
    if (result == keseOK)
        result = file->Read(mRangeFrom);
    if (result == keseOK)
        result = file->Read(mRangeTo);
    if (result == keseOK)
        result = file->Read(mUnknown58);
    if (result == keseOK)
        result = file->Read(mUnknown5c);
    if (result == keseOK)
        result = file->Read(mUnknown60);
    if (result != keseOK)
        return result;
    if (minor >= 21) {
        result = file->Read(mInPercent);
        if (result != keseOK)
            return result;
    }
    result = file->Read(mID);
    return result;
}

void EESMObject::FUN_005b7d69(U32 area, U32 other)
{
    if (mArea == area)
        mArea = other == -1 ? 0 : other;
    else if (mArea == other)
        mArea = area;
    else if (other == -1 && mArea > area)
        mArea--;
}

void EESMObject::FUN_005b7d9f(U32 object, U32 other)
{
    if (mAmongObject == object)
        mAmongObject = other == -1 ? 0 : other;
    else if (mAmongObject == other)
        mAmongObject = object;
    else if (other == -1 && mAmongObject > object)
        mAmongObject--;
    if (mNearObject == object)
        mNearObject = other == -1 ? 0 : other;
    else if (mNearObject == other)
        mNearObject = object;
    else if (other == -1 && mNearObject > object)
        mNearObject--;
}

void EESMObject::FUN_005b7dfc(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mArea, places);
}

void EESMObject::FUN_005b7e0e(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mAmongObject, places);
    FUN_005a9d1b(mNearObject, places);
}

void EESMObject::FUN_005b7e32(U32 unit, U32 other)
{
    S32 count = mUnits.size();

    for (S32 i = 0; i < count; i++) {
        if (mUnits[i] == unit)
            mUnits[i] = other;
    }
}

S32 EESMObject::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;
    U32 unit;

    result = mName.Save(*file);
    count = mUnits.size();
    if (result == keseOK)
        result = file->Write(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            unit = GetUnit(i);
            result = file->Write(unit);
            if (result != keseOK)
                return result;
        }
    }
    if (result == keseOK)
        result = file->Write(mUnknown80);
    if (result == keseOK)
        result = file->Write(mPlayers);
    if (result == keseOK)
        result = file->Write(mType);
    if (result == keseOK)
        result = file->Write(mDbObject);
    if (result != keseOK)
        return result;
    if (minor >= 42) {
        result = file->Write(mAmongObject);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mCountFrom);
    if (result == keseOK)
        result = file->Write(mCountTo);
    if (result == keseOK)
        result = file->Write(mUnknown81);
    if (result == keseOK)
        result = file->Write(mInArea);
    if (result == keseOK)
        result = file->Write(mIsNear);
    if (result == keseOK)
        result = file->Write(mInRange);
    if (result == keseOK)
        result = file->Write(mUnknown74);
    if (result == keseOK)
        result = file->Write(mUnknown78);
    if (result == keseOK)
        result = file->Write(mUnknown7c);
    if (result == keseOK)
        result = file->Write(mArea);
    if (result == keseOK)
        result = file->Write(mDistance);
    if (result == keseOK)
        result = file->Write(mNearObject);
    if (result == keseOK)
        result = file->Write(mProperty);
    if (result == keseOK)
        result = file->Write(mRangeFrom);
    if (result == keseOK)
        result = file->Write(mRangeTo);
    if (result == keseOK)
        result = file->Write(mUnknown58);
    if (result == keseOK)
        result = file->Write(mUnknown5c);
    if (result == keseOK)
        result = file->Write(mUnknown60);
    if (result != keseOK)
        return result;
    if (minor >= 21) {
        result = file->Write(mInPercent);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mID);
    return result;
}

void EESMObject::FUN_005b8f23(const UWideString &name)
{
    UWideString exists = name + " Exists";

    mName = name;
    if (EEWorld::DAT_00918300.mScenarioManager != NULL) {
        U32 place = EEWorld::DAT_00918300.mScenarioManager->FUN_005a3094(this);
        std::vector<EESMCondition *> &conditions = EEWorld::DAT_00918300.mScenarioManager->mConditions;
        for (U32 i = 1; i < conditions.size(); i++) {
            EESMCondition *condition = conditions[i];
            if (condition->mKind == 1 && condition->mObject == place)
                condition->mName = exists;
        }
    }
}
