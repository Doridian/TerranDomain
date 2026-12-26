// "Scenario Manager\EESMEffect.cpp" by the order of .text; the name is the class's.
#include "EESMEffect.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "EESMPlaces.h"

EESMEffect::EESMEffect()
{
    FUN_005ab388();
}

EESMEffect::~EESMEffect()
{
}

void EESMEffect::FUN_005ab388()
{
    mName = "";
    mUnknown28 = "";
    mTextSeconds = 20;
    mText = "";
    mUnknown64 = "";
    mUnknown78 = "";
    mUnknown8c = "";
    mSound = "";
    mObjective = "";
    mUnknownc8 = 0;
    mUnknowncc = 0;
    mUnknownd4 = 7;
    mUnknownd8 = 7;
    mPlayers = 7;
    mUnknowne0 = 8;
    mTextAction = 0;
    mUnknownf4 = 0;
    mPlayerAction = 0;
    mTriggerAction = 0;
    mKind = 1;
    mObjectAction = 0;
    mTech = 0;
    mUnknown128 = 0;
    mArea12c = 0;
    mObject130 = 0;
    mUnknown134 = 15;
    mUnknown138 = 0;
    mWorldAction = 0;
    mObjectiveList = 0;
    mUnknown148 = 0;
    mUnknown11c = -1;
    mUnknown150 = 0;
    mUnknown154 = -1;
    mUnknown108 = 0;
    mUnknown14c = 0;
    mObject = 0;
    mUnknown15c = 0;
    mUnknown160 = 0;
    mArea164 = 0;
    mObject168 = 0;
    mUnknown16c = 1;
    mUnknown170 = 0;
    mUnknown174 = 0;
    mArea178 = 0;
    mObject17c = 0;
    mTrigger = 0;
    mUnknown18d = false;
    mClearsList = true;
    mUnknown18f = true;
    mUnknown190 = false;
    mUnknown191 = true;
    mUnknown192 = true;
    mUnknown110 = 0.0f;
    mUnknown193 = false;
    mComputerAction = 0;
    mArea120 = 0;
    mUnknowne8 = 0;
    mUnknown188 = false;
    mUnknown114 = 0;
    mUnknown118 = 0;
    mObjects.clear();
    mUnknownd0 = 8;
    mObject124 = 0;
    mUnknownec = 0;
    mUnknown189 = false;
    mUnknown18a = false;
    mUnknown18b = false;
    mID = 0;
    mUnknown18c = true;
}

void EESMEffect::FUN_005aeb75(U32 area, U32 other)
{
    if (mArea164 == area)
        mArea164 = other == -1 ? 0 : other;
    else if (mArea164 == other)
        mArea164 = area;
    else if (other == -1 && mArea164 > area)
        mArea164--;
    if (mArea120 == area)
        mArea120 = other == -1 ? 0 : other;
    else if (mArea120 == other)
        mArea120 = area;
    else if (other == -1 && mArea120 > area)
        mArea120--;
    if (mArea12c == area)
        mArea12c = other == -1 ? 0 : other;
    else if (mArea12c == other)
        mArea12c = area;
    else if (other == -1 && mArea12c > area)
        mArea12c--;
    if (mArea178 == area)
        mArea178 = other == -1 ? 0 : other;
    else if (mArea178 == other)
        mArea178 = area;
    else if (other == -1 && mArea178 > area)
        mArea178--;
}

void EESMEffect::FUN_005aec46(U32 object, U32 other)
{
    if (mObject == object)
        mObject = other == -1 ? 0 : other;
    else if (mObject == other)
        mObject = object;
    else if (other == -1 && mObject > object)
        mObject--;
    if (mObject17c == object)
        mObject17c = other == -1 ? 0 : other;
    else if (mObject17c == other)
        mObject17c = object;
    else if (other == -1 && mObject17c > object)
        mObject17c--;
    if (mObject168 == object)
        mObject168 = other == -1 ? 0 : other;
    else if (mObject168 == other)
        mObject168 = object;
    else if (other == -1 && mObject168 > object)
        mObject168--;
    if (mObject130 == object)
        mObject130 = other == -1 ? 0 : other;
    else if (mObject130 == other)
        mObject130 = object;
    else if (other == -1 && mObject130 > object)
        mObject130--;
    if (mObject124 == object)
        mObject124 = other == -1 ? 0 : other;
    else if (mObject124 == other)
        mObject124 = object;
    else if (other == -1 && mObject124 > object)
        mObject124--;
    for (U32 i = 0; i < mObjects.size(); i++) {
        if (mObjects[i] == object)
            mObjects[i] = other == -1 ? 0 : other;
        else if (mObjects[i] == other)
            mObjects[i] = object;
        else if (other == -1 && mObjects[i] > object)
            mObjects[i]--;
    }
}

void EESMEffect::FUN_005aed8b(U32 trigger, U32 other)
{
    if (mTrigger == trigger)
        mTrigger = other == -1 ? 0 : other;
    else if (mTrigger == other)
        mTrigger = trigger;
    else if (other == -1 && mTrigger > trigger)
        mTrigger--;
}

void EESMEffect::FUN_005aedca(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mArea164, places);
    FUN_005a9d1b(mArea120, places);
    FUN_005a9d1b(mArea12c, places);
    FUN_005a9d1b(mArea178, places);
}

void EESMEffect::FUN_005aee0e(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mObject, places);
    FUN_005a9d1b(mObject17c, places);
    FUN_005a9d1b(mObject168, places);
    FUN_005a9d1b(mObject130, places);
    FUN_005a9d1b(mObject124, places);
    for (U32 i = 0; i < mObjects.size(); i++)
        FUN_005a9d1b(mObjects[i], places);
}

void EESMEffect::FUN_005aee85(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mTrigger, places);
}

S32 EESMEffect::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;
    UWideString unused;

    result = mName.Load(*file);
    if (result == keseOK)
        result = mUnknown28.Load(*file);
    if (result == keseOK)
        result = file->Read(mTextSeconds);
    if (result == keseOK)
        result = mText.Load(*file);
    if (result == keseOK)
        result = mUnknown64.Load(*file);
    if (result == keseOK)
        result = mUnknown78.Load(*file);
    if (result == keseOK)
        result = mUnknown8c.Load(*file);
    if (result == keseOK)
        result = mSound.Load(*file);
    if (result == keseOK)
        result = mObjective.Load(*file);
    if (result == keseOK)
        result = file->Read(mUnknownc8);
    if (result == keseOK)
        result = file->Read(mUnknowncc);
    if (result == keseOK)
        result = file->Read(mUnknownd4);
    if (result == keseOK)
        result = file->Read(mUnknownd8);
    if (result == keseOK)
        result = file->Read(mPlayers);
    if (result == keseOK)
        result = file->Read(mUnknowne0);
    if (result == keseOK)
        result = file->Read(mTextAction);
    if (result == keseOK)
        result = file->Read(mUnknownf4);
    if (result == keseOK)
        result = file->Read(mPlayerAction);
    // two actions were taken out of the middle
    if (mPlayerAction >= 12)
        mPlayerAction -= 2;
    if (mPlayerAction >= 12)
        mPlayerAction = 0;
    if (result == keseOK)
        result = file->Read(mTriggerAction);
    if (result == keseOK)
        result = file->Read(mKind);
    if (result == keseOK)
        result = file->Read(mObjectAction);
    if (result == keseOK)
        result = file->Read(mTech);
    if (result == keseOK)
        result = file->Read(mUnknown128);
    if (result == keseOK)
        result = file->Read(mArea12c);
    if (result == keseOK)
        result = file->Read(mObject130);
    if (result == keseOK)
        result = file->Read(mUnknown134);
    if (result == keseOK)
        result = file->Read(mUnknown138);
    if (result == keseOK)
        result = file->Read(mWorldAction);
    if (result == keseOK)
        result = file->Read(mObjectiveList);
    if (result == keseOK)
        result = file->Read(mUnknown148);
    // three properties came into the middle
    if (result == keseOK && major <= 0 && minor < 205) {
        if (mUnknown148 > 16)
            mUnknown148 += 3;
    }
    if (result == keseOK)
        result = file->Read(mUnknown11c);
    if (result == keseOK)
        result = file->Read(mUnknown150);
    if (result == keseOK)
        result = file->Read(mUnknown154);
    if (result == keseOK)
        result = file->Read(mUnknown108);
    if (result == keseOK)
        result = file->Read(mUnknown14c);
    if (result == keseOK)
        result = file->Read(mObject);
    if (result == keseOK)
        result = file->Read(mUnknown15c);
    if (result == keseOK)
        result = file->Read(mUnknown160);
    if (result == keseOK)
        result = file->Read(mArea164);
    if (result == keseOK)
        result = file->Read(mObject168);
    if (result == keseOK)
        result = file->Read(mUnknown16c);
    if (result == keseOK)
        result = file->Read(mUnknown170);
    if (result == keseOK)
        result = file->Read(mUnknown174);
    if (result == keseOK)
        result = file->Read(mArea178);
    if (result == keseOK)
        result = file->Read(mObject17c);
    if (result == keseOK)
        result = file->Read(mTrigger);
    if (result == keseOK)
        result = file->Read(mUnknown18d);
    if (result == keseOK)
        result = file->Read(mClearsList);
    if (result == keseOK)
        result = file->Read(mUnknown18f);
    if (result == keseOK)
        result = file->Read(mUnknown190);
    if (result == keseOK)
        result = file->Read(mUnknown191);
    if (result == keseOK)
        result = file->Read(mUnknown192);
    if (result == keseOK)
        result = file->Read(mUnknown193);
    if (result == keseOK)
        result = file->Read(mComputerAction);
    if (result == keseOK)
        result = file->Read(mArea120);
    if (result == keseOK)
        result = file->Read(mUnknowne8);
    if (result == keseOK)
        result = file->Read(mUnknown188);
    if (result == keseOK)
        result = file->Read(mUnknown110);
    if (result == keseOK)
        result = file->Read(mUnknown114);
    if (result == keseOK)
        result = file->Read(mUnknown118);
    if (result == keseOK)
        result = file->Read(count);
    if (result == keseOK) {
        mObjects.clear();
        for (U32 i = 0; i < count; i++) {
            U32 object;
            result = file->Read(object);
            if (result != keseOK)
                goto done;
            mObjects.push_back(object);
        }
    }
    if (result == keseOK)
        result = file->Read(mUnknownd0);
    if (result == keseOK)
        result = file->Read(mObject124);
    if (result == keseOK)
        result = file->Read(mUnknownec);
    if (result == keseOK)
        result = file->Read(mUnknown189);
    if (result == keseOK)
        result = file->Read(mUnknown18c);
    if (result == keseOK)
        result = file->Read(mID);
    if (result == keseOK)
        result = file->Read(mUnknown18a);
    if (result == keseOK)
        result = file->Read(mUnknown18b);
done:
    return result;
}

S32 EESMEffect::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count;

    result = mName.Save(*file);
    if (result == keseOK)
        result = mUnknown28.Save(*file);
    if (result == keseOK)
        result = file->Write(mTextSeconds);
    if (result == keseOK)
        result = mText.Save(*file);
    if (result == keseOK)
        result = mUnknown64.Save(*file);
    if (result == keseOK)
        result = mUnknown78.Save(*file);
    if (result == keseOK)
        result = mUnknown8c.Save(*file);
    if (result == keseOK)
        result = mSound.Save(*file);
    if (result == keseOK)
        result = mObjective.Save(*file);
    if (result == keseOK)
        result = file->Write(mUnknownc8);
    if (result == keseOK)
        result = file->Write(mUnknowncc);
    if (result == keseOK)
        result = file->Write(mUnknownd4);
    if (result == keseOK)
        result = file->Write(mUnknownd8);
    if (result == keseOK)
        result = file->Write(mPlayers);
    if (result == keseOK)
        result = file->Write(mUnknowne0);
    if (result == keseOK)
        result = file->Write(mTextAction);
    if (result == keseOK)
        result = file->Write(mUnknownf4);
    if (result == keseOK)
        result = file->Write(mPlayerAction);
    if (result == keseOK)
        result = file->Write(mTriggerAction);
    if (result == keseOK)
        result = file->Write(mKind);
    if (result == keseOK)
        result = file->Write(mObjectAction);
    if (result == keseOK)
        result = file->Write(mTech);
    if (result == keseOK)
        result = file->Write(mUnknown128);
    if (result == keseOK)
        result = file->Write(mArea12c);
    if (result == keseOK)
        result = file->Write(mObject130);
    if (result == keseOK)
        result = file->Write(mUnknown134);
    if (result == keseOK)
        result = file->Write(mUnknown138);
    if (result == keseOK)
        result = file->Write(mWorldAction);
    if (result == keseOK)
        result = file->Write(mObjectiveList);
    if (result == keseOK)
        result = file->Write(mUnknown148);
    if (result == keseOK)
        result = file->Write(mUnknown11c);
    if (result == keseOK)
        result = file->Write(mUnknown150);
    if (result == keseOK)
        result = file->Write(mUnknown154);
    if (result == keseOK)
        result = file->Write(mUnknown108);
    if (result == keseOK)
        result = file->Write(mUnknown14c);
    if (result == keseOK)
        result = file->Write(mObject);
    if (result == keseOK)
        result = file->Write(mUnknown15c);
    if (result == keseOK)
        result = file->Write(mUnknown160);
    if (result == keseOK)
        result = file->Write(mArea164);
    if (result == keseOK)
        result = file->Write(mObject168);
    if (result != keseOK)
        return result;
    if (major > 0 || minor >= 42) {
        result = file->Write(mUnknown16c);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mUnknown170);
    if (result == keseOK)
        result = file->Write(mUnknown174);
    if (result == keseOK)
        result = file->Write(mArea178);
    if (result == keseOK)
        result = file->Write(mObject17c);
    if (result == keseOK)
        result = file->Write(mTrigger);
    if (result == keseOK)
        result = file->Write(mUnknown18d);
    if (result == keseOK)
        result = file->Write(mClearsList);
    if (result == keseOK)
        result = file->Write(mUnknown18f);
    if (result == keseOK)
        result = file->Write(mUnknown190);
    if (result == keseOK)
        result = file->Write(mUnknown191);
    if (result == keseOK)
        result = file->Write(mUnknown192);
    if (result != keseOK)
        return result;
    if (major > 0 || minor >= 20) {
        result = file->Write(mUnknown193);
        if (result != keseOK)
            return result;
    }
    result = file->Write(mComputerAction);
    if (result == keseOK)
        result = file->Write(mArea120);
    if (result == keseOK)
        result = file->Write(mUnknowne8);
    if (result == keseOK)
        result = file->Write(mUnknown188);
    if (result == keseOK)
        result = file->Write(mUnknown110);
    if (result == keseOK)
        result = file->Write(mUnknown114);
    if (result == keseOK)
        result = file->Write(mUnknown118);
    if (result == keseOK) {
        count = mObjects.size();
        result = file->Write(count);
    }
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = file->Write(mObjects[i]);
            if (result != keseOK)
                return result;
        }
    }
    if (result == keseOK)
        result = file->Write(mUnknownd0);
    if (result == keseOK)
        result = file->Write(mObject124);
    if (result == keseOK)
        result = file->Write(mUnknownec);
    if (result == keseOK)
        result = file->Write(mUnknown189);
    if (result == keseOK)
        result = file->Write(mUnknown18c);
    if (result == keseOK)
        result = file->Write(mID);
    if (result == keseOK)
        result = file->Write(mUnknown18a);
    if (result == keseOK)
        result = file->Write(mUnknown18b);
    return result;
}
