#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUGLoadGarrison.h"

#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEEvent.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "UnitFunctions.h"

const UString EEUGLoadGarrison::sDataStringID("EEUGLoadGarrison-Data");

EEUGLoadGarrison::EEUGLoadGarrison(EEComplexUnit *container, const UReferenceContainer<EEComplexUnit *> &units,
                                   const U2DPoint<S32> &containerTile, const U2DPoint<S32> &unitTile, float distance,
                                   S32 garrisonCost, S32 garrisonUpgrade, bool isValid, bool unknown1c)
    : EEUGLoadContainer(kGoalLoadGarrison, container, units, containerTile, unitTile, distance, unknown1c)
{
    mGarrisonUpgrade = garrisonUpgrade;
    mGarrisonCost = garrisonCost;
    mIsValid = isValid;
    mActualDestination.SetX(containerTile.GetX());
    mActualDestination.SetY(containerTile.GetY());
    mActualDestination.SetZ(0.0f);
}

EEUGLoadGarrison::EEUGLoadGarrison(EEComplexUnit *container, std::vector<EEComplexUnit *> &units, bool unknown1c)
    : EEUGLoadContainer(kGoalLoadGarrison, container, units, unknown1c)
{
    FUN_006143ea();
}

EEUGLoadGarrison::EEUGLoadGarrison(bool unknown1c) : EEUGLoadContainer(kGoalLoadGarrison, unknown1c)
{
}

EEUGLoadGarrison::~EEUGLoadGarrison()
{
}

void EEUGLoadGarrison::FUN_0061416e()
{
    float distance = mContainer->mClass->mField_194 * 1.2f;
    mMinimumLoadingDistanceSquared = (2.0f > distance ? 2.0f : distance) * (2.0f > distance ? 2.0f : distance);
}

void EEUGLoadGarrison::FUN_006141b6()
{
    float x = mContainer->mTileX;
    float y = mContainer->mTileY;
    mContainer->FUN_005ec443(x, y);
    mContainerRendezvousTile = U2DPoint<S32>(mContainer->mTileX, mContainer->mTileY);
    mLoadableUnitRendezvousTile = mContainerRendezvousTile;
    mActualDestination.SetX(x);
    mActualDestination.SetY(y);
}

void EEUGLoadGarrison::FUN_00614203()
{
    S32 tech = mContainer->mClass->mField_340;
    mIsValid = false;
    EEPlayer *player = mContainer->GetPlayer();
    EETechTreeNode *node = player->GetTechTree()->FUN_004019a1(tech);
    if (node != NULL) {
        EEEvent *event = EEEvent::Get(node->GetEvent());
        U32 effect = event->FUN_005bd4cb(0);
        mGarrisonUpgrade = (effect < kEffectCount ? &DAT_00919e70[effect] : NULL)->newObject;
        EEUnitClass *upgrade = EEUnitClass::DAT_009418a0[mGarrisonUpgrade];
        if (upgrade != NULL) {
            S32 theTech = upgrade->mTech;
            EETechTreeNode *upgradeNode = player->GetTechTree()->FUN_004019a1(theTech);
            if (upgradeNode != NULL)
                if (upgradeNode->FUN_005be746()) {
                    mGarrisonCost = mContainer->mClass->mField_338;
                    mIsValid = true;
                }
        }
    } else if (mContainer->mClass->mIndex == 41 || mContainer->mClass->mIndex == 698) {
        mGarrisonUpgrade = 0;
        mIsValid = true;
        mGarrisonCost = mContainer->mClass->mField_338;
    }
}

EEUnitGoal *EEUGLoadGarrison::FUN_0060a9cf()
{
    return new EEUGLoadGarrison(mContainer, mLoadableUnits, mContainerRendezvousTile, mLoadableUnitRendezvousTile,
                                mMinimumLoadingDistanceSquared, mGarrisonCost, mGarrisonUpgrade, mIsValid,
                                GetUnknown1c());
}

void EEUGLoadGarrison::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadGarrison - Garrison upgrade is %d\n", mGarrisonUpgrade);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadGarrison - Garrison Cost is %d\n", mGarrisonCost);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadGarrison - Is Valid is %d\n", mIsValid == true);
    EEUGLoadContainer::DumpOOSInformation(file);
}

S32 EEUGLoadGarrison::FUN_0060aa2a()
{
    S32 sum = (mIsValid == true) + mGarrisonCost + mGarrisonUpgrade;
    return sum + EEUGLoadContainer::FUN_0060aa2a();
}

void EEUGLoadGarrison::FUN_0060aa52(UWideString &text)
{
    text += "Load Garrison";
}

void EEUGLoadGarrison::FUN_0060aaa1(UWideString &text)
{
    text += "Load Garrison - Part of:";
    EEUGLoadContainer::FUN_0060aaa1(text);
}

S32 EEUGLoadGarrison::FUN_006143ca()
{
    return mGarrisonCost - mContainer->mUnknown284;
}

S32 EEUGLoadGarrison::FUN_006143d7()
{
    return mContainer->mClass->mField_338 - mContainer->mUnknown284;
}

void EEUGLoadGarrison::FUN_006143ea()
{
    FUN_006141b6();
    FUN_0061416e();
    FUN_00614203();
}

void EEUGLoadGarrison::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateGarrisonUpgrade:
        FUN_006147b0();
        break;
    case kStateWaitForGarrisonCost:
        break;
    default:
        EEUGLoadContainer::FUN_0060ab08(unit);
        break;
    }
}

S32 EEUGLoadGarrison::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    S32 result = FUN_0061382c(major, minor, file, sDataStringID);
    if (result == keseOK) {
        result = file.Read(mGarrisonCost);
        if (result == keseOK) {
            result = file.Read(mGarrisonUpgrade);
            if (result == keseOK)
                result = file.Read(mIsValid);
        }
    }
    return result;
}

bool EEUGLoadGarrison::FUN_00614484(EEComplexUnit *unit)
{
    EEComplexUnit *container = mContainer;
    bool result = false;
    std::vector<EEComplexUnit *>::iterator where;

    if (unit != NULL && mContainer != NULL && mLoadableUnits.FUN_00664fda(unit, where)) {
        EEUGLoadGarrison *goal = dynamic_cast<EEUGLoadGarrison *>(mContainer->GetCurrentGoal());
        if (goal != NULL)
            goal->FUN_00613a4c(unit);
        if (unit->mResourceAmount > 0 && mContainer->FUN_005e911a(unit, unit->mResource))
            FUN_0062f4d3(unit, mContainer);
        if (mGarrisonCost == mContainer->mUnknown284 || !mContainer->FUN_005e8830(unit)) {
            if (unit->mHitPoints > 0) {
                unit->FUN_005efcf0(kStateIdle);
                unit->mClass->FUN_0061ad41(unit);
                goto done;
            }
        }
        result = true;
        EESoundObject *sound = EESoundObject::FUN_00405a58(134);
        if (sound != NULL) {
            float volume;
            float pan;
            float pitch;
            container->mClass->FUN_0061e737(container, sound, &volume, &pan, &pitch);
            sound->FUN_004d4a69(volume, pan, pitch);
        }
    }
done:
    return result;
}

void EEUGLoadGarrison::FUN_00628690(EEComplexUnit *unit)
{
    if (unit->mHitPoints > 0) {
        unit->FUN_005efcf0(kStatePrepareToMove);
        unit->mClass->FUN_0061ad41(unit);
    }
}

S32 EEUGLoadGarrison::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = FUN_00613a5c(major, minor, file, sDataStringID);
    if (result == keseOK) {
        result = file.Write(mGarrisonCost);
        if (result == keseOK) {
            result = file.Write(mGarrisonUpgrade);
            if (result == keseOK)
                result = file.Write(mIsValid);
        }
    }
    return result;
}

bool EEUGLoadGarrison::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result;

    switch (trigger) {
    case kTriggerLoadableUnitLoaded:
        if (mContainer->mHitPoints > 0 && unit->mHitPoints <= 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerContainerInRange:
        if (unit != mContainer && mContainer->mHitPoints > 0 && FUN_00613666(unit) && unit->mClass->mField_381 &&
            mContainer->GetState() != kStateGarrisonUpgrade)
            result = true;
        else
            result = false;
        break;
    case kTriggerGarrisonCostMet:
        result = mGarrisonCost == mContainer->mUnknown284;
        break;
    case kTriggerGoalIsLoadContainer:
    case kTriggerGoalIsLoadGarrison:
        result = mKind == kGoalLoadGarrison;
        break;
    case 9006:
        result = false;
        break;
    case 9014:
    case 9015:
        result = true;
        break;
    default:
        result = EEUGLoadContainer::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGLoadGarrison::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    std::vector<EEComplexUnit *> unused;
    bool isSamePlayer = false;

    if (unit->mPlayer == other->mPlayer)
        isSamePlayer = true;
    if (mContainer == unit) {
        if (by != other && by->FUN_005e154f(1) != NULL && by->FUN_005e154f(1)->mKind == kGoalLoadGarrison) {
            by->FUN_005eae25(1);
            return;
        }
        if (isSamePlayer && other != by) {
            mContainer->FUN_004fcad3();
            mContainer = other;
            mContainer->Reference();
            FUN_006143ea();
        }
    }
    if (mLoadableUnits.Contains(unit)) {
        if (isSamePlayer)
            FUN_0061321d(other);
        FUN_00613a4c(unit);
    }
}

void EEUGLoadGarrison::FUN_006147b0()
{
    if (mGarrisonUpgrade != 0) {
        EEUnitClass *upgrade = EEUnitClass::DAT_009418a0[mGarrisonUpgrade];
        if (upgrade != NULL)
            FUN_0062f192(mContainer, mContainer->mPlayer->mPlayerNumber, upgrade);
    }
}

S32 EEUGLoadGarrison::FUN_006147d9()
{
    return mContainer->mUnknown284;
}

S32 EEUGLoadGarrison::FUN_006147e3()
{
    return mContainer->mClass->mField_338;
}

bool EEUGLoadGarrison::FUN_00614a1f(EEComplexUnit *unit)
{
    return true;
}
