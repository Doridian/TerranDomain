#define U2DPOINT_INLINE
#include "EEUGBuildRepair.h"

#include "../common/Fixes.h"
#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPWallManager.h"
#include "EEComputerPlayer.h"
#include "EEDataPreLoading.h"
#include "EEMap.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EEUCBasicCitizen.h"
#include "EEUCGate.h"
#include "EEUGGather.h"
#include "EEUGLocation.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <algorithm>
#ifdef PORT
#include "../aoc/EEE3DEnergyWall.h"
#endif

const UString EEUGBuildRepair::sDataStringID("EEUGBuildRepair-Data");

// dbobjects.index of some
const S32 kFarm = 42;
const S32 kTownCenter = 52;
const S32 kUnknown66 = 66;
const S32 kUnknown240 = 240;
const S32 kUnknown698 = 698;

const S32 kNoTech = 100000;

inline S32 GetTech(S32 unitClass)
{
    if (EEUnitClass::DAT_009418a0[unitClass] != NULL)
        return EEUnitClass::DAT_009418a0[unitClass]->mTech;
    return kNoTech;
}

// The units in the order of how far they are from a tile: the farthest first.
// Not compiled with optimization in the original.
struct Farther_0060ba70 {
    Farther_0060ba70(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(EEUnit *left, EEUnit *right) const;

    U2DPoint<S32> mTile;
};

#pragma optimize("", off)
bool Farther_0060ba70::operator()(EEUnit *left, EEUnit *right) const
{
    S32 leftDistance = mTile.DistanceToSquared(U2DPoint<S32>(left->mTileX, left->mTileY));
    S32 rightDistance = mTile.DistanceToSquared(U2DPoint<S32>(right->mTileX, right->mTileY));
    bool result = leftDistance > rightDistance;
    return result;
}
#pragma optimize("", on)

// random_shuffle's random numbers
struct Random_0042f2cc {
    S32 operator()(S32 count);
};

template <class It>
void FUN_0060dbfb(const It &first, const It &last)
{
    Random_0042f2cc random;
    std::random_shuffle(first, last, random);
}

EEUGBuildRepair::EEUGBuildRepair(EEPlayer *player, EEUnit *target, bool unknown1c)
    : EEUnitGoal(kGoalBuildRepair, unknown1c)
{
    GE3DPoint location;

    mPlayer = player;
    for (EEComplexUnit *part = target->mComplexUnit; part != NULL; part = part->mUnknown1cc)
        target = part;
    mTargetUnit = target;
    target->Reference();
    mTargetClass = mTargetUnit->mClass;
    mTargetType = mTargetClass->mIndex;
    mTargetTechTreeID = GetTech(mTargetType);
    mTargetTechTreeNode = mPlayer->GetTechTree()->FUN_004019a1(mTargetTechTreeID);
    mTargetScale = mTargetUnit->mClass->mField_194;
    if (target->mComplexUnit != NULL) {
        target->mComplexUnit->FUN_00616b0c(location);
    } else {
        KEPT half = 0.5f;
        location.SetX(target->mTileX + half);
        location.SetY(target->mTileY + half);
    }
    FUN_0060e268(GE2DPoint(location.GetX(), location.GetY()));
    mAmountAddedToFirstTick = 0;
    mFirstTickAdjustmentMade = false;
    mConstructionWorkerCountIncremented = false;
    mIsRepair = mTargetUnit->mLink != NULL && mTargetUnit->mComplexUnit->mUnknown340 && mTargetUnit->mClass->mIndex != kFarm;
}

EEUGBuildRepair::~EEUGBuildRepair()
{
    EEComplexUnit *target = dynamic_cast<EEComplexUnit *>(mTargetUnit);
    if (mTargetUnit != NULL) {
        if (mConstructionWorkerCountIncremented)
            target->RemoveBuilder();
        mTargetUnit->FUN_004fcad3();
    }
}

bool EEUGBuildRepair::FUN_0060bc54(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    bool result = false;
    bool isOnTile = false;

    if (mTargetUnit != NULL) {
        EEComplexUnit *target = mTargetUnit->mComplexUnit;
        if (target->mUnknown1d0 != NULL)
            target = FUN_006311a8(unit, target);
        result = FUN_00631537(unit, target);
        if (result && !IS_FARM(target->mClass->mIndex)) {
            target->mClass->FUN_00620a1c(target, &tiles, true, false);
            U32 count = tiles.size();
            for (U32 i = 0; i < count && !isOnTile; i++) {
                if (tiles[i].IsAt(U2DPoint<S32>(unit->mTileX, unit->mTileY)))
                    isOnTile = true;
                else
                    isOnTile = false;
            }
            result = isOnTile;
        }
    }
    return result;
}

bool EEUGBuildRepair::FUN_0060bd19(EEComplexUnit *unit)
{
    EEComplexUnit *target = dynamic_cast<EEComplexUnit *>(mTargetUnit);
    EEPlayer *player = unit->GetPlayer();
    bool result = false;

    target = target->GetFirstPart();
    if (target != NULL && target->mHitPoints >= target->mUpgrade->mHitPoints) {
        if (!target->mUnknown340) {
            if (player != NULL && player->mTechTree != NULL)
                player->mTechTree->FUN_005bc4b6(target->mClass->mTech);
            player->FUN_0055cd08(mTargetUnit->mClass->mIndex);
            target->FUN_005eff65(true, true, true);
#ifdef PORT
            ShowWallEnergy(target);
#endif
            if (player->mComputerPlayer != NULL)
                player->mComputerPlayer->mCivilization->mWalls->FUN_00498017(target);
            if (player == EEWorld::DAT_00918300.GetOwnPlayer()) {
                EESoundObject *sound = target->mUpgrade->mField_150;
                if (sound != NULL)
                    gSoundManager->Play(sound->mSound, sound->mField_7c, 0.0f, 1.0f, false, NULL);
            }
            if (gUIManager->mUnknown12c != NULL)
                gUIManager->mUnknown12c->mUnknown5df = true;
        }
        unit->FUN_005f077c(kNoTech);
        unit->SetUnknown27c(0);
        if (unit->mCurrentGoal == this) {
            for (EEComplexUnit *part = target->mUnknown1d0; part != NULL; part = part->mUnknown1d0)
                part->FUN_00616f30(part->mUpgrade->mHitPoints);
            if (target->mClass->mClassType == kClassMiningBuilding) {
                target->FUN_005efcf0(kStateGatherResource);
                target->mClass->FUN_0061ad41(target);
            }
            if (mConstructionWorkerCountIncremented) {
                target->RemoveBuilder();
                mConstructionWorkerCountIncremented = false;
            }
            result = true;
        }
    }
    return result;
}

void EEUGBuildRepair::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    if (mTargetUnit != NULL) {
        if (FUN_00632a11(unit, mTargetUnit->GetComplexUnit(), location))
            FUN_0060e268(GE2DPoint(location.GetX(), location.GetY()));
        else
            mTargetUnit->mComplexUnit->FUN_00616b0c(location);
        if (unit->mActiveGroup != NULL)
            unit->mActiveGroup->FUN_005df33d(unit, location);
    } else if (mTargetLocation.GetX() > 0.0f) {
        location = mTargetLocation;
    } else {
        unit->FUN_00616b0c(location);
    }
}

// How many hit points the unit adds in a tick
S32 EEUGBuildRepair::FUN_0060bf56(EEComplexUnit *unit, bool isAsking)
{
    EEComplexUnit *target = mTargetUnit->mComplexUnit->GetFirstPart();
    S32 hitPoints = target->mUpgrade->mHitPoints;
    S32 workers = target->mUnknown274;
    S32 amount;

    if (isAsking)
        workers = max(workers, 1);
    if (!unit->GetPlayer()->mUnknownb41) {
        if (target->mUnknown340) {
            amount = UMCeil(hitPoints * (unit->mUpgrade->mRepairRate * 0.01f));
            amount = UMCeil(3.0f / (workers + 2.0f) * amount);
        } else {
            float count = workers;
            float factor = mTargetUnit->mUpgrade->mUnknown94;
            KEPT all = hitPoints;
            KEPT time = mTargetTechTreeNode->FUN_005be76b() * factor;
            float rate = all / (time * (3.0f / (count + 2.0f)));
            amount = min(UMCeil(unit->mUpgrade->mWorkRate * rate / count), hitPoints);
        }
    } else {
        amount = hitPoints - target->mHitPoints;
    }
    amount = max(amount, 1);
    amount = min(amount, hitPoints - target->mHitPoints);
    if (!mConstructionWorkerCountIncremented) {
        if (!isAsking) {
            mFirstTickAdjustmentMade = false;
            mConstructionWorkerCountIncremented = true;
        }
        mAmountAddedToFirstTick = amount;
    } else if (!mFirstTickAdjustmentMade && !isAsking) {
        amount = amount * 2 - mAmountAddedToFirstTick;
        mFirstTickAdjustmentMade = true;
    }
    return amount;
}

void EEUGBuildRepair::FUN_0060c0f5(EEComplexUnit *unit)
{
    if (mTargetUnit->mClass->mClassType == kClassGate) {
        EEComplexUnit *part = FUN_006311a8(unit, mTargetUnit->mComplexUnit);
        FUN_0060b931(mTargetUnit->mComplexUnit, part, NULL);
    }
}

void EEUGBuildRepair::FUN_0060c129(EEComplexUnit *unit)
{
    EEComplexUnit *target = mTargetUnit->mComplexUnit->GetFirstPart();
    EEUnitGoal *goal;

    if (target->FUN_005f3487() && target->mHitPoints > 0) {
        target->FUN_00616c31(false, false, false);
        for (U32 i = 2; i < 7; i++) {
            S32 cost = unit->GetPlayer()->FUN_004a0229(mTargetTechTreeNode->FUN_005be8b4(i, 32, 1.0f));
            unit->GetPlayer()->FUN_0042f783(i, cost);
        }
    }
    if (mTargetLocation.GetX() <= 0.0f)
        goal = new EEUGLocation(target->mModel.GetLocation(), false, true, false, 0.0f, false, 0);
    else
        goal = new EEUGLocation(mTargetLocation, false, true, false, 0.0f, false, 0);
    unit->FUN_005f05bd(goal, false, 0);
}

EEUnitGoal *EEUGBuildRepair::FUN_0060a9cf()
{
    return new EEUGBuildRepair(mPlayer, mTargetUnit, GetUnknown1c());
}

void EEUGBuildRepair::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Location (%6.6f, %6.6f, %6.6f)\n",
            mTargetLocation.GetX(), mTargetLocation.GetY(), mTargetLocation.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Center (%6.6f, %6.6f, %6.6f)\n", mTargetCenter.GetX(),
            mTargetCenter.GetY(), mTargetCenter.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Player Number %d\n", mPlayer->mPlayerNumber);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Unit ID #%08x\n",
            mTargetUnit != NULL ? mTargetUnit->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Class %d\n", mTargetClass->mIndex);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Tech Tree Node ID %d\n", mTargetTechTreeNode->mData->mId);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Tech Tree ID %d\n", mTargetTechTreeID);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Type %d\n", mTargetType);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Target Scale %d\n", mTargetScale);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Amount added to First Tick %d\n", mAmountAddedToFirstTick);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Construction Worker Count Incremented Flag Value %d\n",
            mConstructionWorkerCountIncremented == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair First Tick Adjustment Made Flag Value %d\n",
            mFirstTickAdjustmentMade == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGBuildRepair Is Repair Flag Value %d\n", mIsRepair == true);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGBuildRepair::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mTargetLocation.GetX();
    sum = *(S32 *)&value;
    value = mTargetLocation.GetY();
    sum += *(S32 *)&value;
    value = mTargetLocation.GetZ();
    sum += *(S32 *)&value;
    value = mTargetCenter.GetX();
    sum += *(S32 *)&value;
    value = mTargetCenter.GetY();
    sum += *(S32 *)&value;
    sum += mPlayer->mPlayerNumber;
    sum += (mTargetUnit != NULL ? mTargetUnit->mUnitID : 0) + mTargetClass->mIndex + mTargetTechTreeNode->mData->mId +
           mTargetTechTreeID + mTargetType + mTargetScale + mAmountAddedToFirstTick +
           (mConstructionWorkerCountIncremented == true) + (mFirstTickAdjustmentMade == true) + (mIsRepair == true);
    return sum + EEUnitGoal::FUN_0060aa2a();
}

inline U2DPoint<S32> GetTile(const EEUnit *unit)
{
    return U2DPoint<S32>(unit->mTileX, unit->mTileY);
}

inline GE2DPoint GetPoint(const U2DPoint<S32> &tile)
{
    return GE2DPoint(tile.GetX(), tile.GetY());
}

// The unit goes on with another building near, if there is one that waits for it
bool FUN_0060c407(EEComplexUnit *unit, EEUnit *target)
{
    std::vector<EEComplexUnit *> units;
    GE2DPoint center;
    bool result = false;

    center = GetPoint(GetTile(target));
    if (FUN_00636262(center, 4.0f, units) > 0) {
        std::vector<EEComplexUnit *>::iterator it;
        for (it = units.begin(); it != units.end(); ++it) {
            if (!(*it)->mUnknown340 && *it != target && (*it)->mHitPoints > 0 && (*it)->mClass->Slot54() &&
                (*it)->mUnknown338 && (*it)->mPlayer == unit->mPlayer)
                break;
        }
        if (it != units.end()) {
            unit->FUN_005f05bd(new EEUGBuildRepair((*it)->GetPlayer(), *it, false), false, 0);
            unit->FUN_005efcf0(kStateMoveToRepairSite);
            unit->mClass->FUN_0061ad41(unit);
            result = true;
        }
    }
    return result;
}

// The one that built a granary goes to one of the farms around it
bool FUN_0060c52e(EEComplexUnit *unit, EEComplexUnit *granary)
{
    std::vector<EEUnit *> farms;
    std::vector<EEComplexUnit *> granaries;
    bool result = false;
    S32 distance = 1;

    if (FUN_0062fb49(granary, granaries)) {
        for (std::vector<EEComplexUnit *>::iterator it = granaries.begin(); it != granaries.end(); ++it) {
            EEComplexUnit *farm;
            while ((farm = FUN_0062fc5f((*it)->GetComplexUnit(), true, &distance)) != NULL)
                farms.push_back(farm);
        }
        if (farms.size() > 0) {
            std::sort(farms.begin(), farms.end(), Farther_0060ba70(unit->FUN_00409823()));
            FUN_00629ce5(farms.back()->mComplexUnit, unit);
            result = true;
        }
    }
    return result;
}

// The one that built a place to bring things to gathers something near it
bool FUN_0060c634(EEComplexUnit *unit, EEComplexUnit *storage)
{
    std::vector<EEUnit *> tried;
    std::vector<EEUnit *> unused;
    bool result = false;
    EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());

    EEUnit *resource = citizen->FUN_005fef27(unit, storage, NULL, 6, 1, tried, false);
    if (resource == NULL)
        resource = citizen->FUN_005fef27(unit, storage, NULL, 6, 1, tried, false);
    while (!result && resource != NULL) {
        if (!resource->mClass->mUnknown619 && resource->mClass->mAnimal == 1000 &&
#ifdef PORT
            EEWorld::DAT_00918300.FUN_0052e5f7(resource) >= unit->GetPlayer()->mMostGatherers) {
#else
            EEWorld::DAT_00918300.FUN_0052e5f7(resource) >= (U32)DAT_00917bb0.GetField_10(22)) {
#endif
            tried.push_back(resource);
            resource = citizen->FUN_005fef27(unit, storage, NULL, 6, 1, tried, false);
        } else {
            unit->FUN_005f05bd(new EEUGGather(resource, storage, false), false, 0);
            unit->FUN_005efcf0(kStateMoveToWaitingArea);
            unit->mClass->FUN_0061ad41(unit);
            result = true;
        }
    }
    if (!result && tried.size() > 0) {
        FUN_0060dbfb(tried.begin(), tried.end());
        unit->FUN_005f05bd(new EEUGGather(tried.front(), storage, false), false, 0);
        unit->FUN_005efcf0(kStateMoveToWaitingArea);
        unit->mClass->FUN_0061ad41(unit);
        result = true;
    }
    return result;
}

void EEUGBuildRepair::FUN_0060aa52(UWideString &text)
{
    UWideString line;
    const char *isCounted = mConstructionWorkerCountIncremented ? "true" : "false";
    sprintf(line, "build at %d,%d, obj %d (%s):", UMFloor(mTargetLocation.GetX()), UMFloor(mTargetLocation.GetY()),
            mTargetType, isCounted);
    text += line;
}

void EEUGBuildRepair::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    const char *isCounted = mConstructionWorkerCountIncremented ? "true" : "false";
    const char *name = mTargetUnit != NULL ? (const char *)mTargetUnit->mClass->mName : "None";
    sprintf(line, "BuildRepair: at %d,%d\nObject:%s\nConstructionWorkerCountIncremented:%s\n",
            UMFloor(mTargetLocation.GetX()), UMFloor(mTargetLocation.GetY()), name, isCounted);
    text += line;
}

// Whether the building is a gate that isn't open
bool EEUGBuildRepair::FUN_0060c927(EEComplexUnit *unit)
{
    bool result = false;

    if (mTargetUnit->mClass->mClassType == kClassGate) {
        EEUCGate *gate = dynamic_cast<EEUCGate *>(mTargetUnit->mClass);
        EEComplexUnit *target = mTargetUnit->mComplexUnit;
        if (gate->FUN_00414bea(target) || target->GetState() == kStateClosed)
            result = false;
        else
            result = true;
    }
    return result;
}

void EEUGBuildRepair::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateRepairBuilding:
        FUN_0060cb04(unit);
        break;
    case kStateWaitForBuildSiteToClear:
        FUN_0060dab4(unit);
        break;
    case kStateConvertToLocationGoal:
        FUN_0060c129(unit);
        break;
    case kStateTaskSmartCitizen:
        if (unit->GetPlayer()->Slot74())
            FUN_0060d36c(unit);
        break;
    case kStateInsufficientResources:
        FUN_0060ca22();
        break;
    case kStateChangeTargetForSpecialRepair:
        FUN_0060c0f5(unit);
        break;
    case kStateMoveToRepairSite:
        unit->SetPhysicsAction(0);
        break;
    }
}

void EEUGBuildRepair::FUN_0060ca22()
{
    U2DPoint<S32> tile(mTargetUnit->mTileX, mTargetUnit->mTileY);
    mPlayer->AddEvent(tile, 2, mPlayer, mIsRepair ? 31810 : 10042, false);
}

S32 EEUGBuildRepair::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK) {
        U32 id;
        result = file.Read(id);
        if (result == keseOK) {
            mTargetUnit = (EEUnit *)id;
            result = file.Read(mConstructionWorkerCountIncremented);
            if (result == keseOK) {
                result = file.Read(mFirstTickAdjustmentMade);
                if (result == keseOK) {
                    result = file.Read(mAmountAddedToFirstTick);
                    if (result == keseOK)
                        result = file.Read(mIsRepair);
                }
            }
        }
    }
    return result;
}

void EEUGBuildRepair::FUN_0060cace(EEComplexUnit *unit)
{
    EEComputerPlayer *player = unit->GetPlayer()->mComputerPlayer;
    if (player != NULL && mTargetUnit != NULL) {
        EEComplexUnit *target = mTargetUnit->mComplexUnit;
        if (!target->mUnknown340)
            player->mCivilization->mBuild->FUN_00468218(target);
    }
}

void EEUGBuildRepair::FUN_0060cb04(EEComplexUnit *unit)
{
    EEComplexUnit *target = mTargetUnit->mComplexUnit;
    S32 time;

    unit->FUN_005f077c(mTargetTechTreeID);
    unit->FUN_005f0b9c(mTargetUnit);
    unit->FUN_005efd6d(1, -1, false);
    if (unit->mResourceAmount > 0 && target != NULL && target->mHitPoints > 0 && target->mUnknown340 &&
        target->FUN_005e911a(unit, unit->mResource))
        FUN_0062f4d3(unit, target);
    if (target->mUnknown340)
        unit->SetUnknown2b8(1000);
    else
        unit->SetUnknown2b8(unit->mUpgrade->mWorkRate);
    S32 all = mTargetUnit->mUpgrade->mHitPoints;
    S32 hitPoints = mTargetUnit->mHitPoints;
    if (!unit->GetPlayer()->mUnknownb41)
        time = URound((KEPT)(all - hitPoints) / all * mTargetTechTreeNode->FUN_005be76b());
    else
        time = 1;
    unit->SetUnknown27c(time);
    unit->FUN_005e9770();
    unit->SetPhysicsAction(6);
    unit->FUN_0054a55b(0.0f);
    GEOrientation &velocity = unit->mAngularVelocity;
    velocity.SetYaw(0.0f);
    velocity.SetPitch(0.0f);
    velocity.SetRoll(0.0f);
}

S32 EEUGBuildRepair::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = 3;
    GE3DPoint location;

    if ((S32)mTargetUnit != -1) {
        mTargetUnit = EEWorld::DAT_00918300.GetUnit((U32)mTargetUnit);
        if (mTargetUnit != NULL) {
            mTargetUnit->Reference();
            mPlayer = mTargetUnit->GetPlayer();
            mTargetClass = mTargetUnit->mClass;
            mTargetType = mTargetClass->mIndex;
            mTargetTechTreeID = GetTech(mTargetType);
            mTargetTechTreeNode = mPlayer->GetTechTree()->FUN_004019a1(mTargetTechTreeID);
            mTargetScale = mTargetClass->mField_194;
            result = mTargetTechTreeID != kNoTech ? (S32)keseOK : 3;
            if (mTargetUnit->mComplexUnit != NULL) {
                mTargetUnit->mComplexUnit->FUN_00616b0c(location);
            } else {
                location.SetX(0.5f + mTargetUnit->mTileX);
                location.SetY(mTargetUnit->GetTileY() + 0.5f);
            }
            FUN_0060e268(GE2DPoint(location.GetX(), location.GetY()));
        }
    } else {
        mTargetUnit = NULL;
    }
    if (minor <= 76)
        mConstructionWorkerCountIncremented = false;
    return result;
}

void EEUGBuildRepair::FUN_00628690(EEComplexUnit *unit)
{
    unit->FUN_005efcf0(kStateMoveToRepairSite);
    unit->mClass->FUN_0061ad41(unit);
}

S32 EEUGBuildRepair::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 id = mTargetUnit->mUnitID;
        result = file.Write(id);
        if (result == keseOK) {
            result = file.Write(mConstructionWorkerCountIncremented);
            if (result == keseOK) {
                result = file.Write(mFirstTickAdjustmentMade);
                if (result == keseOK) {
                    result = file.Write(mAmountAddedToFirstTick);
                    if (result == keseOK)
                        result = file.Write(mIsRepair);
                }
            }
        }
    }
    return result;
}

// Whether something stands on the last of the building's tiles
bool EEUGBuildRepair::FUN_0060cdcf()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    bool result = false;

    FUN_00635629(mTargetUnit, tiles);
    for (U32 i = 0; i < tiles.size(); i++) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(tiles[i].GetX(), tiles[i].GetY());
        FUN_00629759(mPlayer, mTargetType, tile, false, units);
        if (units.size() > 1 || (units.size() == 1 && units[0] != mTargetUnit))
            result = true;
#ifdef PORT
        else if (result)
            break;
#endif
        else
            result = false;
    }
    return result;
}

// Whether the place is free to build on
bool EEUGBuildRepair::FUN_0060ced6()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    std::vector<EEUnit *> parts;
    bool result = true;

    SPEND(4, tiles.size());
    if (!IS_FARM(mTargetType)) {
        if (mTargetUnit->mClass->mClassType == kClassGate) {
            EEComplexUnit *part = mTargetUnit->mComplexUnit;
            while (part->mUnknown1cc != NULL)
                part = part->mUnknown1cc;
            parts.push_back(part);
            while ((part = part->mUnknown1d0) != NULL)
                parts.push_back(part);
        }
        FUN_00635629(mTargetUnit, tiles);
        for (U32 i = 0; i < tiles.size(); i++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles[i].GetX(), tiles[i].GetY());
#ifdef PORT
            if (tile == NULL && IsFixed(kFixBuildingsEndAtTheMapsEdge))
                continue;
#endif
            FUN_00629759(mPlayer, mTargetType, tile, false, units);
            // without a use, as an assertion may leave them (EEUnit::FUN_006163f3)
            if (units.size() > 0 && !(units.size() == 1 && units[0] == mTargetUnit) &&
                !(units.size() == 1 && units[0]->mClass->mIndex == kUnknown240 && mTargetType == kUnknown66))
                result = false;
            else
                result = !FUN_006297c1(mPlayer, mTargetType, tile, false, units);
            // the gate's own parts don't matter
            if (!(!result && parts.size() > 0))
                continue;
            for (U32 j = 0; j < units.size() && !result; j++)
                result = std::find(parts.begin(), parts.end(), units.begin()[j]) != parts.end();
        }
    }
    return result;
}

// Whether a building can stand there with the units that do
bool EEUGBuildRepair::FUN_0060d12a()
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    std::vector<EEUnit *> parts;
    bool result = true;

    FUN_00635629(mTargetUnit, tiles);
    FUN_0063646b(tiles, units);
    if (mTargetUnit->mClass->mClassType == kClassGate) {
        EEComplexUnit *part = mTargetUnit->mComplexUnit;
        while (part->mUnknown1cc != NULL)
            part = part->mUnknown1cc;
        parts.push_back(part);
        while ((part = part->mUnknown1d0) != NULL)
            parts.push_back(part);
    }
    // without a use, as an assertion may leave them (EEUnit::FUN_006163f3)
    U32 i = 0;
    if (units.size() > 0) {
        for (U32 count = units.size(); i < count && result; i++) {
            if (units[i] != mTargetUnit && !(units[i]->mClass->mIndex == kUnknown240 && mTargetType == kUnknown66 &&
                                             units[i]->mPlayer == mPlayer)) {
                if (!(parts.size() > 0) || std::find(parts.begin(), parts.end(), units[i]) == parts.end()) {
                    result = FUN_0062e5d2(units[i], mPlayer, mTargetType, false) != 2;
                    if (units[i]->FUN_005f3487() && units[i]->mHitPoints > 1)
                        result = false;
                }
            }
        }
    }
    return result;
}

// A robotic farm needs nobody, so who built it goes on as from a granary
#ifdef PORT
#define IS_GRANARY(unitClass) ((unitClass)->IsGranary() || (unitClass)->mIndex == 826)
#else
#define IS_GRANARY(unitClass) (unitClass)->IsGranary()
#endif

// What a citizen of a person does by itself after it has built something
void EEUGBuildRepair::FUN_0060d36c(EEComplexUnit *unit)
{
    if (mTargetUnit != NULL) {
        EEComplexUnit *target = mTargetUnit->mComplexUnit;
        if (mTargetUnit->mClass->mIndex == kFarm) {
            if (EEWorld::DAT_00918300.FUN_0052e5f7(mTargetUnit) < 1) {
                unit->FUN_005f05bd(new EEUGGather(mTargetUnit, NULL, false), false, 0);
                unit->FUN_005efcf0(kStateMoveToResource);
                unit->mClass->FUN_0061ad41(unit);
            } else {
                FUN_0060c52e(unit, target);
            }
        } else if (IS_GRANARY(mTargetUnit->mClass)) {
            if (unit->mResourceAmount > 0 && target->FUN_005e911a(unit, unit->mResource))
                FUN_0062f4d3(unit, target);
            FUN_0060c52e(unit, target);
        } else if (mTargetUnit->mClass->mIsInSet9 && !mTargetUnit->mClass->mUnknown61e) {
            EEUnit *next = unit->GetPlayer()->FUN_00556490(unit);
            if (next != NULL) {
                unit->FUN_005f05bd(new EEUGBuildRepair(next->GetPlayer(), next, false), false, 0);
                unit->FUN_005efcf0(kStateMoveToRepairSite);
                unit->mClass->FUN_0061ad41(unit);
            }
        } else if (mTargetUnit->mClass->FUN_00404aee() && target != NULL) {
            if (unit->mResourceAmount > 0 && target->FUN_005e911a(unit, unit->GetResource()))
                FUN_0062f4d3(unit, target);
            if (mUnknown1c)
                FUN_0060c634(unit, target);
        } else {
            FUN_0060c407(unit, mTargetUnit);
        }
    }
}

void EEUGBuildRepair::FUN_0060d4d0(EEComplexUnit *unit)
{
    U2DPoint<S32> tile(mTargetUnit->mTileX, mTargetUnit->mTileY);
    FUN_0063892e(mTargetUnit, mTargetUnit->mClass, mTargetUnit->mPlayer, tile, false);
}

bool EEUGBuildRepair::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint location;
    EEComplexUnit *target = dynamic_cast<EEComplexUnit *>(mTargetUnit);
    bool result = false;

    switch (trigger) {
    case kTriggerBuildingDestroyed:
        if (mTargetUnit == NULL || mTargetUnit->mHitPoints == 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerBuildingRepaired:
        if (mTargetUnit == NULL || FUN_0060bd19(unit))
            result = true;
        else
            result = false;
        break;
    case kTriggerRepairSiteInRange:
        result = FUN_0060bc54(unit);
        break;
    case kTriggerBuildSiteClear:
        result = FUN_0060ced6();
        if (!result && mTargetUnit != NULL && !IS_FARM(mTargetUnit->mClass->mIndex))
            FUN_0060d4d0(mTargetUnit->mComplexUnit);
        break;
    case kTriggerBuildSiteVisible:
        if (mTargetUnit != NULL) {
            unit->mModel.GetLocation().GetPosition(location);
            const float &lineOfSight = unit->mUpgrade->mLineOfSight;
            float one = lineOfSight;
            float other = lineOfSight;
            S32 scale = mTargetUnit->mClass->mField_194;
            if (location.DistanceToSquared(mTargetCenter) <= one * other + scale)
                result = true;
            else
                result = false;
        }
        break;
    case kTriggerBuildSiteValid:
        result = FUN_0060d12a();
        break;
    case kTriggerBuildingNotPaidFor:
        if (!target->mUnknown338 && mTargetUnit != NULL &&
            !mTargetUnit->GetPlayer()->FUN_0055574d(target->GetFirstPart()->mClass->mTech, 32, true, true, 3, 0))
            result = true;
        else
            result = false;
        break;
    case kTriggerGoalIsBuild:
        if (!mIsRepair || (mTargetUnit != NULL && mTargetUnit->mClass->IsGranary()))
            result = true;
        else
            result = false;
        break;
    case kTriggerCannotAffordRepair:
        if (mIsRepair) {
            EEComplexUnit *first = target->GetFirstPart();
            S32 amount = FUN_0060bf56(unit, true);
            result = !unit->GetPlayer()->FUN_00556854(first, unit, amount);
        } else {
            result = false;
        }
        break;
    case kTriggerRepairIsSpecialUnit:
        result = FUN_0060c927(unit);
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGBuildRepair::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (mTargetUnit != NULL && mTargetUnit->mComplexUnit != NULL && mTargetUnit->mComplexUnit == unit) {
        mTargetUnit->mComplexUnit->FUN_004fcad3();
        EEUnit *target;
        if (!(other->GetPlayer() != mPlayer && mPlayer->mIsEnemy[other->GetPlayer()->mPlayerNumber] != 0)) {
            target = other;
            other->Reference();
        } else {
            target = NULL;
        }
        mTargetUnit = target;
    }
}

void EEUGBuildRepair::FUN_0060d7a5(EEComplexUnit *unit)
{
    if (mTargetUnit != NULL) {
        EEComplexUnit *target = mTargetUnit->mComplexUnit->GetFirstPart();
        S32 all = target->mUpgrade->mHitPoints;
        if (target->mHitPoints < all && !EEWorld::DAT_00918300.mUnknownba0) {
            if (!mConstructionWorkerCountIncremented)
                target->mUnknown274++;
            S32 amount = FUN_0060bf56(unit, false);
            if (IS_FARM(mTargetType) && target->mHitPoints == 1 && !target->mUnknown338) {
                target->mUnknown338 = true;
                unit->GetPlayer()->FUN_0055be2c(mTargetTechTreeNode, 32, 1.0f);
            }
            if (!mIsRepair || unit->GetPlayer()->FUN_00556854(target, unit, amount)) {
                S32 hitPoints = target->mHitPoints + amount;
                if (hitPoints > all)
                    hitPoints = all;
                if (target->FUN_005f3487() && hitPoints > 1) {
                    // the foundation becomes a building
                    target->FUN_00616f30(hitPoints);
                    if (mTargetTechTreeNode->mData->mKind == 4) {
                        if (target->mPlayer != EEWorld::DAT_00918300.GetOwnPlayer()) {
                            UWideString format;
                            UWideString name;
                            UWideString text;
                            gResource->GetString(30478, format);
                            gResource->GetString(mTargetUnit->mClass->mNameString, name);
                            sprintf(text, (const char *)format, (const char *)target->GetPlayer()->mName, (const char *)name);
                            gUserInterfaceThread->FUN_00661f79(text, 1);
                        }
                        EESoundObject *sound = EESoundObject::FUN_00405a58(958);
                        if (sound != NULL)
                            sound->FUN_004d4a51();
                    }
                    target->GetPlayer()->FUN_0055cd84(mTargetUnit->mClass->mIndex);
                    target->FUN_00616bf5(false);
                    gDataPreLoadingThread->FUN_004ceef4(target->mPlayer->mPlayerNumber, target->mClass->mIndex);
                    for (EEComplexUnit *part = target->mUnknown1d0; part != NULL; part = part->mUnknown1d0) {
                        part->FUN_00616f30(2);
                        part->GetPlayer()->FUN_0055cd84(part->mClass->mIndex);
                        part->FUN_00616bf5(false);
                        gDataPreLoadingThread->FUN_004ceef4(part->mPlayer->mPlayerNumber, part->mClass->mIndex);
                        part->FUN_005ec237();
                    }
                    target->FUN_005ec237();
                } else {
                    target->FUN_00616f30(hitPoints);
                }
                if (mIsRepair)
                    target->GetPlayer()->FUN_0055be2c(mTargetTechTreeNode, 32, (KEPT)amount / all);
                S32 most = target->mUpgrade->mHitPoints;
                S32 now = target->mHitPoints;
                S32 time;
                if (!unit->GetPlayer()->mUnknownb41)
{
                    float factor = target->mUpgrade->mUnknown94;
                    time = URound(mTargetTechTreeNode->FUN_005be76b() * factor * ((KEPT)(most - now) / most));
                } else
                    time = 1;
                unit->SetUnknown27c(time);
            }
        }
        if (target->mUnknown340)
            unit->SetUnknown2b8(1000);
        else
            unit->SetUnknown2b8(unit->mUpgrade->mWorkRate);
    }
}

void EEUGBuildRepair::FUN_0060dab4(EEComplexUnit *unit)
{
    unit->SetPhysicsAction(3);
    unit->FUN_0054a55b(0.0f);
    GEOrientation &velocity = unit->mAngularVelocity;
    velocity.SetYaw(0.0f);
    velocity.SetPitch(0.0f);
    velocity.SetRoll(0.0f);
    unit->FUN_005efd6d(7, -1, false);
    if (!IS_FARM(mTargetUnit->mClass->mIndex))
        FUN_0060d4d0(mTargetUnit->mComplexUnit);
}

bool EEUGBuildRepair::FUN_004c209f(EEComplexUnit *unit)
{
    return unit->mClass->mClassType == kClassLandCitizen || unit->mClass->mClassType == kClassNavalCitizen;
}

void EEUGBuildRepair::FUN_0060aaf0(GE3DPoint &location)
{
    location = mTargetLocation;
}

void EEUGBuildRepair::FUN_0060e268(const GE2DPoint &center)
{
    mTargetLocation.SetX(center.GetX());
    mTargetLocation.SetY(center.GetY());
    mTargetLocation.SetZ(0.0f);
    FUN_0060e284();
}

void EEUGBuildRepair::FUN_0060e284()
{
    float half = mTargetScale * 0.5f;
    mTargetCenter.SetX(mTargetLocation.GetX() + half);
    mTargetCenter.SetY(mTargetLocation.GetY() + half);
}

S32 Random_0042f2cc::operator()(S32 count)
{
    S32 last = count - 1;

    if (last < 0)
        last = 0;
    return gPhysicsThread->FUN_005531c2(0, last);
}
