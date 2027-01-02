#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EEAIPathArea.h"
#include "EEAIPathSubSector.h"
#include "EECPAGOrder.h"
#include "EECPAttackCommander.h"
#include "EECPAttackFormation.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCombatManager.h"
#include "EECPIntelligence.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EETechTree.h"
#include "EEUCTransport.h"
#include "EEUGLoadTransport.h"
#include "EEUGLocation.h"
#include "EEUnitAction.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"
#include "../common/Fixes.h"

#ifdef PORT
#include "UnitClassRows.h"
#endif
#include <algorithm>

const U32 kBadPlaceTime = 30000;
const S32 kNearWall = 9;                        // squared
const U32 kFlyingTransports = 11;               // the epoch from which there are some
const float kChanceOfNoTransport = 0.15f;
const float kChanceOfWallsAndWater = 0.8f;

const float kChanceOfShore = 0.1f;
const float kHurtShare = 0.75f;
const float kCameShare = 0.7f;

// (our names) the ways to find where to put ashore, from the air
enum {
    kLandAtFarm = 0,                            // of the enemy
    kLandAnywhere = 4                           // of its continent, unless it is water
};

// (our name) the farthest tile first
struct Farther_0044d9fa {
    Farther_0044d9fa(const U2DPoint<S32> &tile) : mTile(tile) {}
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
    {
        return mTile.DistanceToSquared(left) > mTile.DistanceToSquared(right);
    }

    U2DPoint<S32> mTile;
};

// ee:0044dae0: the template of 0042f21c for eight bytes, with a name of its own
template <class Iterator>
void FUN_0044dae0(UNCHANGED Iterator &first, UNCHANGED Iterator &last)
{
    ShuffleRandom random;
    std::random_shuffle(first, last, random);
}

EECPASGLand::EECPASGLand(EECPAttackGroup *group, S32 kind)
    : EECPAttackSubGroup(group, kind), mTransport(NULL), mUnknown240(0), mUnknown244(0), mUnknown248(false)
{
}

EECPASGLand::~EECPASGLand()
{
}

void EECPASGLand::FUN_00446bb6(const U2DPoint<S32> &tile)
{
    std::vector<BadPlace>::iterator place;

    for (place = mBadPlaces.begin(); place != mBadPlaces.end(); ++place)
        if (*place == tile)
            break;
    if (place != mBadPlaces.end())
        (*place).mUntil = gPhysicsThread->mTime + kBadPlaceTime;
    else {
        mBadPlaces.push_back(BadPlace());
        mBadPlaces.back().mTile = tile;
        mBadPlaces.back().mUntil = gPhysicsThread->mTime + kBadPlaceTime;
    }
}

void EECPASGLand::FUN_00459b93(const EECPAGTask &task)
{
    if (mState != kGroupState2006 && mTransport != NULL)
        FUN_00446d64();
    EECPAttackSubGroup::FUN_00459b93(task);
}

void EECPASGLand::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
    if (unit->mUnit->mUnknown1d8 == NULL)
        EECPAttackSubGroup::FUN_00459ca3(unit, target, from);
}

void EECPASGLand::Slot140()
{
    EECPILocation place(mTask.mLocation);
    U2DPoint<S32> from;

    from = FUN_0045c904();
    if (from.GetX() != kOffTheMap) {
        FUN_00447079();
        if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(place.mTile) == NULL) {
            S32 x;
            S32 y;

            EEWorld::DAT_00918300.GetMap()->FUN_005185ca(GE3DPoint(0.0f, 0.0f, 0.0f), x, y);
            place.mTile.SetXY(x, y);
        }
        Slot178(from, place.mTile);
    } else if (mTransport != NULL)
        mState = kGroupState2006;
    else
        mState = kGroupState9001;
}

void EECPASGLand::FUN_00446d64()
{
    FUN_00447079();
}

bool EECPASGLand::FUN_00446d69()
{
    std::vector<EECPASTargetUnit *> targets;
    U2DPoint<S32> at;
    S32 count = 0;
    bool isDone = true;

    if (mUnknown234.GetX() != 0 && mUnknown234.GetY() != 0) {
        isDone = mTargets.size() != 0;
        if (isDone) {
            for (S32 i = mTargets.size() - 1; i >= 0; i--)
                if (mTargets[i]->mUnit->GetTilePoint().IsAt(mUnknown234))
                    targets.push_back(mTargets[i]);
                else {
                    U16 wall = DAT_00917bc8.FUN_0042c557(mUnknown234.GetX(), mUnknown234.GetY());

                    if (wall == DAT_00917bc8.FUN_0044650d(mTargets[i]->mUnit))
                        targets.push_back(mTargets[i]);
                }
            isDone = false;
            if (!targets.empty())
                for (S32 i = mUnits.size() - 1; i >= 0 && !isDone; i--)
                    for (S32 j = targets.size() - 1; j >= 0; j--) {
                        EECPASTargetUnit *target = targets[j];

                        if (mUnits[i]->FUN_00463b0d(target)
                            && !mUnits[i]->mUnit->FUN_005ec9bb(target->mUnit, true)) {
                            isDone = true;
                            break;
                        }
                        count++;
                    }
        }
        if (!isDone) {
            FUN_0045a524(at, true, true);

            EEAIPathSubSector *subSector = DAT_00917bc8.FUN_0042c52f(mUnknown234.GetX(), mUnknown234.GetY());

            if (subSector != NULL && subSector->mKind == kPathAreaWall) {
                U2DPoint<S32> nearest = subSector->mTiles.GetClosestPoint(at);

                if (!nearest.IsAt(mUnknown234)) {
                    mUnknown234 = nearest;
                    isDone = true;
                }
            }
        }
    }
    return isDone;
}

bool EECPASGLand::FUN_00447013()
{
    std::vector<EEComplexUnit *> units;

    FUN_00448cde(units);
    return units.size() == 0;
}

void EECPASGLand::FUN_0045a1b0()
{
    FUN_00447079();
    EECPAttackSubGroup::FUN_0045a1b0();
}

void EECPASGLand::FUN_0044706e()
{
    mBadPlaces.clear();
}

void EECPASGLand::FUN_00447079()
{
    EECPASGTransport *transport = mTransport;

    FUN_0044706e();
    if (transport != NULL) {
        mTransport = NULL;

        EECPAttackSubGroup *group = dynamic_cast<EECPAttackSubGroup *>(transport);

        if (group != NULL) {
            if (transport->mUnknown4 == this)
                transport->FUN_00450c80();
            group->Dereference();
        }
    }
    FUN_004470d5();
}

void EECPASGLand::FUN_004470d5()
{
    mMeeting.Clear();
    mLand.SetXY(0, 0);
    mUnknown1f4.Clear();
    mEmbark.SetXY(0, 0);
}

bool EECPASGLand::FUN_00447118(const U2DPoint<S32> &tile)
{
    bool isBad = false;
    std::vector<BadPlace>::iterator place;

    for (place = mBadPlaces.begin(); place != mBadPlaces.end(); ++place)
        if (*place == tile)
            break;
    if (place != mBadPlaces.end()) {
        if ((*place).mUntil > gPhysicsThread->mTime)
            isBad = true;
        else
            mBadPlaces.erase(place);
    }
    return isBad;
}

bool EECPASGLand::FUN_00447184()
{
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    bool isOther = false;

    if (transport != NULL)
        switch (transport->mKind) {
        case kSubGroupSeaTransport:
            isOther = FUN_0044b87d();
            break;
        case kSubGroupAirTransport:
            isOther = FUN_0044b30d();
            break;
#ifdef PORT
        case kSubGroupSpaceTransport:
            isOther = FUN_0044b87d(true);
            break;
#endif
        }
    return isOther;
}

KEPT EECPASGLand::FUN_0045abc1(EECPAttackSubGroup *other)
{
    KEPT share = 0.0f;

    if (mState == kGroupState2006 && mTransport != NULL) {
        EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);

        if (transport != NULL)
            share = transport->FUN_0045abc1(NULL);
    } else
        share = EECPAttackSubGroup::FUN_0045abc1(other);
    return share;
}

EEAIContinent *EECPASGLand::FUN_00447227(U16 from, U16 to, U32)
{
    EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(from);

    if (from == to && (continent == NULL || continent->mKind == kContinentLand))
        continent = *&DAT_00917bc8.mContinents[to];
    else if (mLand.GetX() != 0 || mLand.GetY() != 0)
        continent = DAT_00917bc8.GetContinentOf(DAT_00917bc8.FUN_004258f9(mLand));
    else
        continent = DAT_00917bc8.GetContinentOf(DAT_00917bc8.FUN_004258f9(mTask.mLocation.mTile));
    return continent;
}

void EECPASGLand::FUN_0045ad2f()
{
    mPassable.SetAll();
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        mUnits[i]->mUnit->mClass->FUN_0061e60c(At(mUnits, i)->mUnit, mPassable);
        mPassable.FUN_0044e4ba(mPassable);
    }
    mPassable.mUnknown0 = mPlayer->mPlayerNumber;
    mPassable.mIsPassable[kPathAreaWall] = true;
    mPassable.mIsPassable[kPathAreaGate] = true;
}

void EECPASGLand::FUN_0045b045(const U2DPoint<S32> &from, const U2DPoint<S32> &to, float *costs)
{
    U16 fromContinent = DAT_00917bc8.GetContinentAt(from);
    U16 toContinent = DAT_00917bc8.GetContinentAt(to);
    float weight = 0.0f;
    S32 inForests = 0;
    S32 flown = 0;
    S32 shipped = 0;
    bool isWall = false;
    bool theIsWater = false;
    bool isWater = theIsWater;
    S32 i;
    bool isBoth = false;

    for (i = 0; i < kWayCosts; i++)
        costs[i] = 1.0f;
    costs[6] = 0.0f;
    costs[3] = FUN_0045b064();
    costs[2] = FUN_0045a2da();
    if (costs[3] == 1.0f) {
        EEAIPathSubSector *subSector = DAT_00917bc8.FUN_0042c52f(from.GetX(), from.GetY());

        if (subSector != NULL) {
            for (i = subSector->mNeighbours.size() - 1; i >= 0; i--)
                if (At(subSector->mNeighbours, i) != NULL) {
                    if (!isWall && At(subSector->mNeighbours, i)->mKind == kPathAreaWall)
                        isWall = true;
                    else if (!isWater) {
                        S32 kind = At(subSector->mNeighbours, i)->mKind;

                        if (kind == kPathAreaDeepWater || (kind > kPathAreaOutside && kind <= kPathAreaDeepPositive))
                            isWater = true;
#ifdef PORT
                        if (kind == kPathAreaSpace)
                            isWater = true;
#endif
                    }
                }
            if (isWall && isWater) {
                costs[3] = gPhysicsThread->FUN_005531a8(0.02f, 0.15f);
                costs[2] = gPhysicsThread->FUN_005531a8(0.02f, 0.15f);
                isBoth = true;
            }
        }
    }
    for (i = mUnits.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass = At(mUnits, i)->mUnit->mClass;

        if (unitClass->mField_1e9 && !mUnknown248)
            flown++;
        if (unitClass->mField_1ea)
            shipped++;
        if (unitClass->mField_3ac)
            inForests++;
        weight += At(mUnits, i)->mUnknown64 * 1.23f;
    }
    if (toContinent != fromContinent) {
        costs[1] = 0.02f;
#ifdef PORT
        costs[kWayCostSpace] = 0.03f;
#endif
        if (mPlayer->mTechTree->GetCurrentEpoch() >= (S32)kFlyingTransports && flown != 0)
            costs[5] = 0.0f;
    } else {
        if (mPlayer->mTechTree->GetCurrentEpoch() > 0 && shipped != 0 && (mRole == kRoleAttack || mRole == kRoleNone)
            && gPhysicsThread->GetRandomPart() > kChanceOfNoTransport
            && (!isBoth || gPhysicsThread->GetRandomPart() > kChanceOfWallsAndWater) && weight != 0.0f) {
            KEPT each = weight / mUnits.size();
#ifndef PORT
            weight = each;
#endif
            costs[1] = 0.0f > 1.0f - each ? 0.0f : 1.0f - each;
        }
#ifdef PORT
        if (mPlayer->mTechTree->GetCurrentEpoch() >= 14 && shipped != 0 && (mRole == kRoleAttack || mRole == kRoleNone)
            && weight != 0.0f)
            costs[kWayCostSpace] = (std::max)(0.0f, (float)(1.0f - weight / mUnits.size()));
#endif
        // weight may have been divided already
        if (mPlayer->mTechTree->GetCurrentEpoch() >= (S32)kFlyingTransports && flown != 0
            && gPhysicsThread->GetRandomPart() > kChanceOfNoTransport && weight != 0.0f) {
            KEPT each = weight / mUnits.size();
            costs[5] = 0.0f > 1.0f - each ? 0.0f : 1.0f - each;
        }
    }
    if (costs[1] != 1.0f) {
        if (mPassable.mIsPassable[kPathAreaDeepWater])
            costs[1] = 0.0f;
        else if (costs[1] == 0.0f)
            costs[1] = 0.02f;
    }
#ifdef PORT
    if (costs[kWayCostSpace] != 1.0f) {
        if (mPassable.mIsPassable[kPathAreaSpace])
            costs[kWayCostSpace] = 0.0f;
        else if (costs[kWayCostSpace] == 0.0f)
            costs[kWayCostSpace] = 0.02f;
    }
#endif
    if (inForests == mUnits.size())
        costs[0] = 0.0f;
}

bool EECPASGLand::FUN_0045b231(EECPAttackSubGroup *other, std::vector<EEComplexUnit *> &units)
{
    EECPILocation place;
    EECPASGLand *land = dynamic_cast<EECPASGLand *>(other);
    EECPAttackSubGroupUnit *made = NULL;
    bool isDone = false;

    if (land != NULL) {
        land->mBounds = mBounds;
        land->mUnknowncc = mUnknowncc;
        land->mTask = mTask;
        land->mUnknowne4 = mUnknowne4;
        land->mUnknown1f4 = mUnknown1f4;
        land->mMeeting = mMeeting;
        land->mEmbark = mEmbark;
        land->mLand = mLand;
        land->mGroup = mGroup;
        land->mUnknown190 = mUnknown190;
        land->mUnknown188 = NULL;
        land->mNextGuard = 0;
        land->mNextGo = 0;
        land->mNextFollow = 0;
        land->mNextTargets = 0;
        land->mNextUpdate = 0;
        land->mUnknown1ac = 0;
        land->mNextPlace = 0;
        land->mReach = mReach;
        land->mUnknown1b0 = mUnknown1b0;
        land->mState = kGroupIdle;
        land->mKind = mKind;
        land->mUnknown1dc = mUnknown1dc;
        land->mUnknown1dd = mUnknown1dd;
        land->mUnknown1de = mUnknown1de;
        land->mUnknown1df = mUnknown1df;
        land->mCaution = mCaution;
        land->mGatherUntil = mGatherUntil;
        land->mRole = mRole;
        land->mUnknown1e0 = mUnknown1e0;
        land->mUnknown178 = mUnknown178;
        if (units.size() > 0) {
            mSplitCount++;
            if (mTransport != NULL)
                land->mTask.mUnknown30 = false;
            land->mSplitCount = mSplitCount;
            for (S32 i = units.size() - 1; i >= 0; i--) {
                EEComplexUnit *&unit = units[i];

                made = FUN_00455331(unit, land, false);
                made->Slot48();
                if (land->mUnknown1df)
                    made->mUnknown82 = true;
                land->mUnits.push_back(made);
            }
            land->FUN_0045aa2f();
            isDone = units.size() > 0;
            FUN_0045d927(units);
        }
        if (mUnits.size() > 0)
            FUN_0045d7bb();
        if (land->mUnits.size() > 0)
            land->FUN_0045d7bb();
    } else
        isDone = EECPAttackSubGroup::FUN_0045b231(other, units);
    return isDone;
}

S32 EECPASGLand::FUN_00447a2a()
{
    S32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (unit->mUnknown1d8 != NULL && unit->mUnknown1d8->FUN_0044e4e0(unit))
            count++;
    }
    return count;
}

S32 EECPASGLand::FUN_00447a72()
{
    std::vector<EEComplexUnit *> units;

    FUN_00448b9a(units);
    return units.size();
}

S32 EECPASGLand::Slot1F4(S32 &air, S32 &sea, S32 &onlyAir)
{
    S32 count = 0;

    SPEND(20, mUnits.size());
    air = 0;
    sea = 0;
    onlyAir = 0;
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEUnitClass *unitClass = At(mUnits, i)->mUnit->mClass;

        if (unitClass->mField_1b0 == 0) {
            if (unitClass->mField_1e8)
                air += unitClass->mField_1ac;
            if (unitClass->mField_1e9)
                onlyAir += unitClass->mField_1ac;
            if (unitClass->mField_1ea)
                sea += unitClass->mField_1ac;
            if (unitClass->mField_1e8 || unitClass->mField_1e9 || unitClass->mField_1ea)
                count++;
        }
    }
    return count;
}

bool EECPASGLand::FUN_0045bd56()
{
    SubGroupUnitsByArea areas;
    SubGroupUnitsByArea::iterator at;
    EECPAGOrder order;
    bool isDone = EECPAttackSubGroup::FUN_0045bd56();

    SPEND(8, mUnits.size());
    if (isDone && mUnits.size() > 1) {
        FUN_0045b826(areas, true);
        if (areas.size() > 1) {
            order.mKind = kOrderSplit;
            order.mUnknown30 = kSplitByArea;
            order.FUN_00441f22(this);
            order.mIsSet = true;
            mGroup->mOrders.push_back(order);
        }
        for (at = areas.begin(); at != areas.end(); ++at)
            delete (*at).second;
    }
    FUN_0045d7bb();
    return isDone;
}

void EECPASGLand::FUN_0045bfc9(std::vector<EEComplexUnit *> &units)
{
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    bool isDone = false;
    U32 count;

    units.clear();
    if (transport != NULL && mSplit != kSplitNotAboard) {
        if (transport->FUN_0045b1f7() > 0)
            isDone = FUN_00447dec(units);
        else {
            FUN_00448b9a(units);
            isDone = units.size() > 0;
        }
    }
    if (!isDone && mSplit == kSplitNotAboard) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (At(mUnits, i)->mUnit->mUnknown1d8 == NULL)
                units.push_back(At(mUnits, i)->GetUnit());
        isDone = units.size() != 0;
    }
    if (!isDone) {
        if (transport != NULL && transport->FUN_0045b1f7() > 0)
            FUN_00448cde(units);
        else
            EECPAttackSubGroup::FUN_0045bfc9(units);
    }
    count = units.size();
    if (count >= FUN_00409870() && !units.empty())
        units.pop_back();
}

bool EECPASGLand::FUN_00447dec(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEComplexUnit *> unused;
    std::vector<EEComplexUnit *> outside;
    bool isAny = false;

    units.clear();
    if (mTransport != NULL && FUN_0045b1f7() > 1) {
        EECPAttackSubGroup *transports = dynamic_cast<EECPAttackSubGroup *>(mTransport);

        if (transports != NULL && transports->FUN_0045b1f7() > 0) {
            EEComplexUnit *transport = transports->FUN_00409883(0);
            EEUCTransport *transportClass = dynamic_cast<EEUCTransport *>(transport->mClass);

            for (S32 i = mUnits.size() - 1; i >= 0; i--)
                if (!mUnits[i]->FUN_004447a1()) {
                    EEComplexUnit *unit = At(mUnits, i)->mUnit;

                    if (unit->mUnknown1d8 == NULL
                        && (unit->mCurrentGoal == NULL || dynamic_cast<EEUGLoadTransport *>(unit->mUnknown1ec) == NULL))
                        outside.push_back(At(mUnits, i)->GetUnit());
                    else
                        dynamic_cast<EEUGLoadTransport *>(unit->mUnknown1ec);
                }
            dynamic_cast<EEUCTransport *>(transport->GetClass())->FUN_0060a1fe(&outside, transport, &units);
            isAny = units.size() != 0;
        }
    }
    return isAny;
}

KEPT EECPASGLand::FUN_00447fdd()
{
    KEPT distance = 0.0f;

    if (mTransport != NULL)
        distance = FUN_0045b752(dynamic_cast<EECPAttackSubGroup *>(mTransport));
    return distance;
}

// (our name) what a group on land goes for
struct IsLandTarget {
    IsLandTarget(const U2DPoint<S32> &wall, EECPASGLand *group, EEPlayer *player, bool isAll, bool withWalls, bool withGates,
                 bool isAtWall)
        : mWall(wall), mGroup(group), mPlayer(player), mIsAll(isAll), mWithWalls(withWalls), mWithGates(withGates),
          mIsAtWall(isAtWall)
    {
        mEnemy = group->mTask.GetPlayerNumber();
    }

    bool operator()(EEComplexUnit *unit) const
    {
        if (unit->mPlayer != mPlayer && unit->mHitPoints > 0)
            return FUN_00445c85(unit);
        return false;
    }
    bool FUN_00445c85(EEComplexUnit *unit) const;
    // (our name) whether it is what the group goes through, or something that fights
    bool IsWorthIt(EEComplexUnit *unit) const
    {
        if (unit->mClass->Slot54()) {
            if (unit->mClass->mIndex == kUnitAirportPart || unit->FUN_005f3487())
                return false;
            if (unit->mClass->mIsInSet9 && !unit->mClass->mUnknown61e) {
                if (unit->mClass->mClassType == kClassGate) {
                    if (!mWithGates)
                        return false;
                    if (mIsAtWall && mWall.DistanceToSquared(U2DPoint<S32>(unit->mTileX, unit->mTileY)) > kNearWall
                        && DAT_00917bc8.FUN_0042c557(mWall.GetX(), mWall.GetY()) != DAT_00917bc8.FUN_0044650d(unit))
                        return false;
                } else {
                    if (!mWithWalls)
                        return false;
                    if (mIsAtWall && mWall.DistanceToSquared(U2DPoint<S32>(unit->mTileX, unit->mTileY)) >= kNearWall
                        && DAT_00917bc8.FUN_0042c557(mWall.GetX(), mWall.GetY()) != DAT_00917bc8.FUN_0044650d(unit))
                        return false;
                }
            }
        }
        return !unit->mClass->mField_245
            || (unit->mClass->mAttack != 0 && unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit);
    }

    U2DPoint<S32> mWall;                // 0    where it breaks through
    EECPASGLand *mGroup;                // 8
    EEPlayer *mPlayer;                  // c    whose group it is
    S32 mEnemy;                         // 10   the number of whom it's to attack
    bool mIsAll;                        // 14   those of his other enemies too
    bool mWithWalls;                    // 15
    bool mWithGates;                    // 16
    bool mIsAtWall;                     // 17   walls only near mWall
};

bool IsLandTarget::FUN_00445c85(EEComplexUnit *unit) const
{
    bool isSo = false;

    if (unit->mUnknown33b)
        return false;
    if (((EEPlayer *)unit->mPlayer)->mPlayerNumber != mEnemy && (!mIsAll || !mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)))
        return false;
    if (!EEUUGetIsUnitClassTargetable(unit->mClass))
        return false;
    if (IsWorthIt(unit)) {
        isSo = true;
        // a computer player that is hard sees all
        if (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer->mComputerPlayer))
            isSo = FUN_00631b64(unit, mPlayer, true);
        if (isSo && mGroup->mTransport != NULL && mGroup->mUnknown240 == 1) {
            EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mGroup->mTransport);

#ifdef PORT
            if (!IsFixed(kFixGroupsShootWhileTheyWait))
#endif
            if (transport->FUN_00459aad() && mGroup->FUN_0045b7bc(transport) < 100.0f)
                isSo = !((KEPT)unit->mHitPoints / unit->mUpgrade->mHitPoints > 0.15f);
        }
    }
    if (mGroup->mTask.mUnknown2c == 3 && isSo && mGroup->mTask.mTarget != NULL) {
        isSo = unit == mGroup->mTask.mTarget;
        if (!isSo) {
            EETechTreeNode *node = mGroup->mTask.mTarget->FUN_0040dce7();

            if (node != NULL) {
                if (node->mData->mKind != kTechWonder)
                    isSo = true;
                else if (((EEPlayer *)unit->mPlayer)->IsEnemy((EEPlayer *)mGroup->mTask.mTarget->mPlayer) || unit->mClass->Slot54()) {
                    isSo = false;
                    if (unit->FUN_00406d5e(mGroup->mTask.mTarget) > 36.0f) {
                        if (unit->mClass->mIsInSet9 && !unit->mClass->mUnknown61e) {
                            if (unit->mClass->mClassType == kClassGate)
                                isSo = mWithGates && (!mIsAtWall || mWall.DistanceToSquared(unit->GetTilePoint()) <= kNearWall);
                            else
                                isSo = mWithWalls && (!mIsAtWall || mWall.DistanceToSquared(unit->GetTilePoint()) < kNearWall);
                        }
                    } else
                        isSo = !unit->mUnknown347 || (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalBuildRepair);
                } else
                    isSo = !unit->mUnknown347 || (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalBuildRepair);
            }
        }
    }
    return isSo;
}

void EECPASGLand::Slot158(const U2DRectangle<S32> &area, bool isAll)
{
    std::vector<EEComplexUnit *> units;
    U16 wall = mUnknown234.GetX() == 0 && mUnknown234.GetY() == 0
        ? 0 : DAT_00917bc8.FUN_0042c557(mUnknown234.GetX(), mUnknown234.GetY());
    bool isAtWall = false;

    if (mUnknown234.GetX() != 0 || mUnknown234.GetY() != 0) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mUnknown234);

        isAtWall = tile != NULL && tile->FUN_0044e46e(mPlayer);
    }

    if (FUN_00488b73(area, units, IsLandTarget(mUnknown234, this, mUnknown190, isAll, true, true, isAtWall), true) != 0) {
        mTargets.reserve(units.size());
        mLesserTargets.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EECPASTargetUnit *target = EECPASTargetUnit::FUN_0045b4a7(units[i]);
            EEUnitClass *unitClass = units[i]->mClass;

            if (unitClass->mIsInSet9 && !unitClass->mUnknown61e) {
                mLesserTargets.push_back(target);
                if (mState == kGroupState2002
                    && (mUnknown234.DistanceToSquared(target->mUnit->GetTilePoint()) <= kNearWall
                        || DAT_00917bc8.FUN_0044650d(target->mUnit) == wall)) {
                    target = EECPASTargetUnit::FUN_0045b4a7(units[i]);
                    mTargets.push_back(target);
                }
            } else {
                mTargets.push_back(target);
                if (unitClass->mUnknown61e || unitClass->mClassType == kClassGate
                    || (target->mUnit->FUN_0040dce7() != NULL
                        && target->mUnit->FUN_0040dce7()->mData->mKind == kTechWonder)) {
                    target = EECPASTargetUnit::FUN_0045b4a7(At(units, i));
                    mLesserTargets.push_back(target);
                }
            }
        }
    }
}

bool EECPASGLand::FUN_0045c8ba(const EECPILocation &place)
{
    std::vector<U32> classes;
    EECPILocation there(place);
    bool isSo = false;
    bool isFlown = false;

    SPEND(5, mUnits.size());
    if (mUnits.size() > 0) {
        if (there.FUN_0047c537()) {
            U16 here = FUN_0045c5f0();
            EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(place.mTile.GetX(), place.mTile.GetY());

            if (continent != NULL) {
                if (here == continent->mNumber)
                    isSo = true;
                else if (continent->mKind != kContinentCliff) {
                    bool isAmongCliffs = DAT_00917bc8.FUN_004264fc(continent->mNumber, kContinentCliff);
                    S32 i;

                    for (i = mUnits.size() - 1; i >= 0 && !isSo; i--) {
                        EEUnitClass *unitClass = At(mUnits, i)->mUnit->mClass;

                        if (!isAmongCliffs)
                            isSo = unitClass->mField_1e9 || unitClass->mField_1ea;
                        else {
                            isSo = unitClass->mField_1e9;
                            isFlown = true;
                        }
                    }
                    if (isSo == true && continent->mKind == kContinentWater) {
                        isSo = false;
                        for (i = mUnits.size() - 1; i >= 0 && !isSo; i--)
                            isSo = CAN_ENTER(mUnits[i]->mUnit, 1);
                    }
#ifdef PORT
                    if (isSo && continent->mKind == kContinentSpace) {
                        isSo = false;
                        for (i = mUnits.size() - 1; i >= 0 && !isSo; i--)
                            isSo = CAN_ENTER(mUnits[i]->mUnit, kTerrainSpace);
                    }
#endif
                }
            }
        }
    } else
        isSo = true;
    if (isSo && isFlown)
        isSo = mPlayer->FUN_00431269(kClassHelicopterTransport, classes) != 0;
    return isSo;
}

bool EECPASGLand::FUN_00448471(EEAIPathSubSector *subSector)
{
    bool isSo = true;

    if (subSector != NULL
        && (subSector->mKind == kPathAreaWall || subSector->mKind == kPathAreaGate || subSector->mKind == kPathAreaBuilding)) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(subSector->mCenter);

        if (tile != NULL)
            for (RTSTUnitList *entry = tile->mFirstUnit; entry != NULL && isSo == true; entry = entry->mNext) {
                EEComplexUnit *unit = (EEComplexUnit *)entry->mUnit;

                if (unit->mHitPoints > 0) {
                    EEUnitClass *unitClass = unit->mClass;

                    if (unitClass->mIsInSet9 || unitClass->mClassType == kClassGate)
                        isSo = !mUnknown190->IsNoEnemy((EEPlayer *)unit->mPlayer);
                    else if (unit->mClass->Slot54() && unit->mClass->mField_37c && mUnknown190->IsEnemy((EEPlayer *)unit->mPlayer))
                        isSo = false;
                    else
                        isSo = true;
                }
            }
    }
    return isSo;
}

bool EECPASGLand::FUN_00448564(EEAIPathSubSector *subSector)
{
    bool isSo = false;

    if (subSector != NULL
        && (subSector->mKind == kPathAreaWall || subSector->mKind == kPathAreaGate || subSector->mKind == kPathAreaBuilding)) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(subSector->mCenter);

        if (tile != NULL)
            for (RTSTUnitList *entry = tile->mFirstUnit; entry != NULL && !isSo; entry = entry->mNext) {
                EEComplexUnit *unit = (EEComplexUnit *)entry->mUnit;

                if (unit->mHitPoints > 0) {
                    if (unit->mClass->mIsInSet9)
                        isSo = true;
                    else if (unit->mClass->mClassType == kClassGate)
                        isSo = !subSector->FUN_0042e9de(mUnknown190->mPlayerNumber);
                    else
                        isSo = unit->mClass->Slot54() && unit->mClass->mField_37c && !unit->FUN_005f3487();
                    if (isSo == true)
                        isSo = !mPlayer->IsNoEnemy((EEPlayer *)unit->mPlayer);
                }
            }
    }
    return isSo;
}

bool EECPASGLand::FUN_00448667()
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEComplexUnit *> transports;
    std::vector<TransportLoad> loads;
    std::vector<EEComplexUnit *> others;
    bool isAny = false;
    S32 i;

    if (mTransport != NULL) {
        FUN_00448b46(units);
        if (units.size() > 0) {
            EECPAttackSubGroup *theGroup = dynamic_cast<EECPAttackSubGroup *>(mTransport);
            EECPAttackSubGroup *aGroup = theGroup;

            EECPAttackSubGroup *group;
            group = aGroup;
            if (group != NULL)
                if (group->FUN_0045b1f7() > 0) {
                    for (i = 0; i < (S32)group->FUN_00409870(); i++)
                        transports.push_back(group->FUN_00409883(i));

                    EEComplexUnit *transport = transports.back();

                    dynamic_cast<EEUCTransport *>(transport->GetClass())->FUN_0060a1fe(&units, transport, &others);
                }
        }
        for (i = transports.size() - 1; i >= 0; i--) {
            loads.push_back(TransportLoad());

            TransportLoad &load = loads.back();

            load.mTransport = transports[i];
            load.FUN_00448929();
            if (load.mTransport->mHitPoints > 0)
                while (!units.empty()) {
                    if (units.back()->mUnknown1d8 == NULL) {
                        if (load.mSize + units.back()->GetClass()->mField_1ac > load.mTransport->mClass->mField_1b0)
                            break;
                        if (load.mTransport->GetWaypointCount() == 0 && load.mTransport->mUnknown33e
                            && units.back()->GetWaypointCount() == 0 && units.back()->mUnknown33e
                            && dynamic_cast<EEUGLoadTransport *>(units.back()->GetUnknown1ec()) == NULL) {
                            isAny = true;
                            i = -1;
                            break;
                        }
                        load.mUnits.push_back(units.back());
                        load.mSize += units.back()->mClass->mField_1ac;
                    }
                    units.pop_back();
                }
            if (units.size() == 0)
                break;
        }
    }
    return isAny;
}

#ifdef PORT
// (our name) the spaces that a continent borders on, or is
static void GetSpacesOf(EEAIContinent *continent, std::vector<U16> &spaces)
{
    std::vector<U16> others;

    if (continent->mKind == kContinentSpace)
        spaces.push_back(continent->mNumber);
    DAT_00917bc8.FUN_0042559f(others, continent->mNumber);
    for (U16 other : others)
        if (DAT_00917bc8.mContinents[other] != NULL && DAT_00917bc8.mContinents[other]->mKind == kContinentSpace)
            spaces.push_back(other);
}

bool EECPASGLand::FUN_00448943(EEAIContinent *from, EEAIContinent *to, const U2DPoint<S32> &at, U2DPoint<S32> &found,
                               bool isBySpace)
#else
bool EECPASGLand::FUN_00448943(EEAIContinent *from, EEAIContinent *to, const U2DPoint<S32> &at, U2DPoint<S32> &found)
#endif
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U16> areas;
    bool isDone = false;

    if (from != NULL && to != NULL) {
#ifdef PORT
        const S32 which = isBySpace ? EEAIContinentManager::kFindSpaceAreas : 1;
        U16 area = DAT_00917bc8.FUN_00425f9f(at, which);

        if (area != 0)
            from->FUN_004220cb(area, tiles, which);
        else if (isBySpace) {
            std::vector<U16> others;

            GetSpacesOf(from, areas);
            GetSpacesOf(to, others);
            areas.erase(std::remove_if(areas.begin(), areas.end(),
                                       [&others](U16 space) {
                                           return std::find(others.begin(), others.end(), space) == others.end();
                                       }),
                        areas.end());
            if (areas.size() > 0)
                from->FUN_00421946(areas, tiles, which);
            else
                from->FUN_004218cb(to->mNumber, tiles);
        }
#else
        U16 area = DAT_00917bc8.FUN_00425f9f(at, 1);

        if (area != 0)
            from->FUN_004220cb(area, tiles);
#endif
        else {
            for (S32 i = from->mShipAreas.size() - 1; i >= 0; i--)
                if (std::find(to->mShipAreas.begin(), to->mShipAreas.end(), from->mShipAreas[i]) != to->mShipAreas.end())
                    areas.push_back(from->mShipAreas[i]);
            if (areas.size() > 0)
                from->FUN_00421946(areas, tiles);
            else
                from->FUN_004218cb(to->mNumber, tiles);
        }
        if (from != to)
            std::sort(tiles.begin(), tiles.end(), Farther_0044d9fa(at));
        else
            std::sort(tiles.begin(), tiles.end(), Farther_0044d9fa(found));
        while (!tiles.empty()) {
            if (FUN_0044a9c5(tiles.back())) {
                found = tiles.back();
                isDone = true;
                break;
            }
            tiles.pop_back();
        }
    }
    return isDone;
}

void EECPASGLand::FUN_00448b46(std::vector<EEComplexUnit *> &units)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->GetUnit()->mUnknown1d8 == NULL)
            units.push_back(mUnits[i]->GetUnit());
}

void EECPASGLand::FUN_00448b9a(std::vector<EEComplexUnit *> &units)
{
    units.clear();
    if (mTransport != NULL) {
        EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);

        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (!mUnits[i]->FUN_004447a1()) {
                EEComplexUnit *unit = mUnits[i]->mUnit;
                EEAIContinent *continent;

                if (unit->mUnknown1d8 == NULL) {
                    bool isLeft = false;

                    if (unit->mClass->mField_1b0 != 0)
                        isLeft = true;
                    else
                        switch (transport->mKind) {
                        case kSubGroupSeaTransport:
#ifdef PORT
                        case kSubGroupSpaceTransport:
#endif
                            if (!unit->mClass->mField_1ea || unit->mTileX == kOffTheMap)
                                isLeft = true;
                            else {
                                continent = DAT_00917bc8.FUN_0042c49a(unit);
                                isLeft = continent == NULL || continent->mKind == kContinentCliff
                                    || continent->mKind == kContinentWater || continent->mKind == kContinentOutside;
                            }
                            break;
                        case kSubGroupAirTransport:
                            if (!unit->mClass->mField_1e9 || unit->mTileX == kOffTheMap)
                                isLeft = true;
                            else {
                                continent = DAT_00917bc8.FUN_0042c49a(unit);
                                isLeft = continent == NULL || continent->mKind == kContinentWater;
                            }
                            break;
                        }
                    if (isLeft)
                        units.push_back(unit);
                }
            }
    }
}

void EECPASGLand::FUN_00448cde(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEComplexUnit *> outside;
    std::vector<EEComplexUnit *> transports;
    std::vector<TransportLoad> loads;
    EECPAttackSubGroup *group = NULL;
    S32 i;

    units.clear();
    if (mTransport != NULL) {
        FUN_00448b46(outside);
        if (outside.size() > 0) {
            group = dynamic_cast<EECPAttackSubGroup *>(mTransport);
            if (group != NULL && group->FUN_0045b1f7() > 0) {
                for (i = 0; i < (S32)group->FUN_00409870(); i++)
                    transports.push_back(group->FUN_00409883(i));

                EEComplexUnit *transport = transports.back();

                dynamic_cast<EEUCTransport *>(transport->GetClass())->FUN_0060a1fe(&outside, transport, &units);
            }
        }
        for (i = transports.size() - 1; i >= 0; i--) {
            loads.push_back(TransportLoad());

            TransportLoad &load = loads.back();

            load.mTransport = transports[i];
            load.FUN_00448929();
            if (load.mTransport->mHitPoints > 0)
                while (!outside.empty()) {
                    if (outside.back()->mUnknown1d8 == NULL) {
                        if (outside.back()->mClass->mField_1ac + load.mSize > load.mTransport->mClass->mField_1b0)
                            break;
                        load.mUnits.push_back(outside.back());
                        load.mSize += outside.back()->mClass->mField_1ac;
                    }
                    outside.pop_back();
                }
            if (outside.empty())
                break;
        }
        if (group != NULL && group->FUN_0045b1f7() > 0)
            while (outside.size() > 0) {
                units.push_back(outside.back());
                outside.pop_back();
            }
    }
}

void EECPASGLand::FUN_0045e6d1(U32 state, U32 time)
{
    U32 old = mState;

    mState = state;
    switch (state) {
    case kGroupIdle:
        if (mTransport != NULL)
            FUN_00446d64();
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        break;
    case kGroupState1004:
        break;
    case kGroupState1005:
        break;
    case kGroupSplits:
        FUN_0045bb4c(true);
        break;
    case kGroupState1007:
        FUN_0045bb4c(false);
        break;
    case kGroupState2000:
        Slot140();
        break;
    case kGroupState2002:
        break;
    case kGroupState2003:
        mUnknown234.SetXY(0, 0);
        mUnknowncc.Clear();
        if (mWay.size() != 0) {
            mUnknowncc.mTile = mWay.front().mTile;
            mWay.pop_front();
        }
        break;
    case kGroupState2004:
        break;
    case kGroupState2005:
        FUN_0044c1dc();
        break;
    case kGroupState2006:
        if (mTransport != NULL) {
            EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
            U32 transportState = transport->mState;

            if (!mMeeting.FUN_0044e547() || FUN_00447118(mMeeting.mTile))
                FUN_00447184();
            if (mPlayer->mDifficulty != 0)
                mPlayer->mCombatManager->FUN_0046ff24(this);
            mTransport->FUN_00445a0f(mMeeting);
            mUnknown240 = 2;
            if (transportState == kGroupState8003)
                transport->FUN_0045e6d1(kGroupState8003, time);
        }
        break;
    case kGroupState2007:
        break;
    case kGroupState3003:
        break;
    case kGroupFights:
        if (FUN_0045e325())
            FUN_0045e6d1(kGroupRetreats, time);
        break;
    case kGroupState8000:
        FUN_0045be53(true);
        break;
    case kGroupState9001:
        break;
    case kGroupState9002:
        mSplit = kSplitNotAboard;
        FUN_0045bb4c(false);
        break;
    default:
        mState = old;
        EECPAttackSubGroup::FUN_0045e6d1(state, time);
        break;
    }
}

void EECPASGLand::FUN_0045eb89(U32 time)
{
    U32 delay = 2500;
    bool isNot;
    bool isDone;

    if ((mNextTargets <= time || mState == kGroupState2002) && mUnits.size() > 0 && mState != kGroupState2006
        && mState != kGroupRetreats)
        FUN_0045be53(true);
    else
        FUN_0045ef78(time);
    FUN_0045f154(time);
    switch (mState) {
    case kGroupIdle:
        if ((isNot = !FUN_0045e888(kGroupIfAnyUnitToo, time)))
            FUN_0045e6d1(kGroupAsks, time);
        else if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (FUN_0045e888(kGroupIfNotThere, time))
            FUN_0045e6d1(kGroupState1004, time);
        else if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupReturns, time);
        else {
            if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
                FUN_0045e6d1(kGroupIdle, time);
            else
                FUN_0045edf6(time);
        }
        break;
    case kGroupAsks:
        if (FUN_0045e888(kGroupIfNoneCame, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasUnits, time))
            FUN_0045e6d1(kGroupGathers, time);
        break;
    case kGroupGathers:
        if ((isNot = !FUN_0045e888(kGroupIfAnyUnitToo, time)))
            FUN_0045e6d1(kGroupReturns, time);
        else {
            isDone = FUN_0045e888(kGroupIfSplit, time);
            if (isDone)
                FUN_0045e6d1(kGroupIdle, time);
            else
                mSplit = kSplitNever;
            if (!isDone && FUN_0045e888(kGroupIfGathered, time))
                FUN_0045e6d1(kGroupIdle, time);
        }
        break;
    case kGroupLeaves:
        break;
    case kGroupState1004:
        if (FUN_0045e888(kGroupIfTaskGoesOn, time)) {
            if (FUN_0045e888(kGroupIfAnyUnit, time))
                FUN_0045e6d1(kGroupState2000, time);
            else
                FUN_0045e6d1(kGroupIdle, time);
        } else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupSplits:
        if (FUN_0045e888(kGroupIfAlways, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState1007:
        if (!FUN_0045e888(kGroupIfTaskGoesOn, time) && !FUN_0045e888(kGroupIfAnyAboard, time))
            FUN_0045e6d1(kGroupIdle, time);
        if ((isNot = !FUN_0045e888(kGroupIfTransport, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfTransportTakesNone, time))
            FUN_0045e6d1(kGroupIdle, time);
        else
            FUN_0045e6d1(kGroupState2005, time);
        break;
    case kGroupState2000:
        if (FUN_0045e888(kGroupIfTransport, time))
            FUN_0045e6d1(kGroupState8000, time);
        else {
            if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
                FUN_0045e6d1(kGroupIdle, time);
            else if (FUN_0045e888(kGroupIfWayFound, time))
                FUN_0045e6d1(kGroupState2003, time);
            else if (FUN_0045e888(kGroupIfHasTargets, time))
                FUN_0045e6d1(kGroupFights, time);
        }
        delay = 500;
        break;
    case kGroupGoes:
        if (FUN_0045edf6(time))
            break;
        if (FUN_0045e888(kGroupIfHasTargets, time)) {
            FUN_0045e6d1(kGroupFights, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time))) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        if (FUN_0045e888(kGroupIfCame, time) && FUN_0045e888(kGroupIfWallInWay, time)) {
            FUN_0045e6d1(kGroupState2002, time);
            break;
        }
        if (FUN_0045e888(kGroupIfStopped, time)) {
            isDone = FUN_0045e888(kGroupIfWallInWay, time);
            if (isDone)
                FUN_0045e6d1(kGroupState2002, time);
            else {
                FUN_0045e6d1(kGroupState2003, time);
                isDone = true;
            }
            if (isDone)
                break;
        }
        if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupReturns, time);
        break;
    case kGroupState2002:
        if ((isNot = !FUN_0045e888(kGroupIfWallInWay, time))) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        if (FUN_0045edf6(time))
            break;
        if ((isNot = !FUN_0045e888(kGroupIfWallDone, time))) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        if (!FUN_0045e888(kGroupIfWallStill, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState2003:
        if (FUN_0045edf6(time))
            break;
        if (FUN_0045e888(kGroupIfHasTargets, time)) {
            FUN_0045e6d1(kGroupFights, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfWayGoesOn, time))
            FUN_0045e6d1(kGroupGoes, time);
        else if (FUN_0045e888(kGroupIfReturns, time))
            FUN_0045e6d1(kGroupReturns, time);
        else
            FUN_0045e6d1(kGroupState2004, time);
        break;
    case kGroupState2004:
        if (FUN_0045e888(kGroupIfTransport, time)) {
            FUN_0045e6d1(kGroupState8000, time);
            break;
        }
        if (FUN_0045edf6(time))
            break;
        if (FUN_0045e888(kGroupIfHasTargets, time)) {
            FUN_0045e6d1(kGroupFights, time);
            break;
        }
        FUN_0045e888(kGroupIfTaskGoesOn, time);
        FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState2005:
        if ((isNot = !FUN_0045e888(kGroupIfTransport, time))) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time))) {
            if ((isNot = !FUN_0045e888(kGroupIfAnyAboard, time))) {
                FUN_0045e6d1(kGroupIdle, time);
                break;
            }
        }
        if ((isNot = !FUN_0045e888(kGroupIfRoom, time)))
            FUN_0045e6d1(kGroupState1007, time);
        else if (FUN_0045e888(kGroupIfAllAboard, time))
            FUN_0045e6d1(kGroupState2006, time);
        else if (FUN_0045e888(kGroupIfBesideTransport, time))
            FUN_0045e6d1(kGroupState2005, time);
        else if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupState3003, time);
        break;
    case kGroupState2006:
        if (FUN_0045e888(kGroupIfNoneAboard, time)) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        isDone = FUN_0045e888(kGroupIfMeetsElsewhere, time);
        if (!isDone)
            isDone = FUN_0045e888(kGroupIfTransportIdle, time);
        if (isDone)
            FUN_0045e6d1(kGroupState2007, time);
        if (isDone)
            break;
        if (!FUN_0045e888(kGroupIfAllAboard, time) && !FUN_0045e888(kGroupIfNoneAboard, time))
            FUN_0045e6d1(kGroupState9002, time);
        break;
    case kGroupState2007:
        if (FUN_0045e888(kGroupIfAllAboard, time))
            FUN_0045e6d1(kGroupState2006, time);
        else if (FUN_0045e888(kGroupIfNoneAboard, time))
            FUN_0045e6d1(kGroupIdle, time);
        else
            FUN_0045e6d1(kGroupState9002, time);
        break;
    case kGroupFights:
        if ((isNot = !FUN_0045e888(kGroupIfHasTargets, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfRetreats, time))
            FUN_0045e6d1(kGroupRetreats, time);
        break;
    case kGroupState3003:
        if ((isNot = !FUN_0045e888(kGroupIfTransport, time))) {
            FUN_0045e6d1(kGroupIdle, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfHasTargets, time))) {
            FUN_0045e6d1(kGroupState2005, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfBesideTransport, time))
            FUN_0045e6d1(kGroupState2005, time);
        break;
    case kGroupRetreats:
        if (FUN_0045e888(kGroupIfStopped, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState6000:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (!FUN_0045e888(kGroupIf3005, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupGuards:
        if (FUN_0045e888(kGroupIfHasTargets, time)) {
            FUN_0045e6d1(kGroupFights, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfTargetNear, time))
            FUN_0045e6d1(kGroupPatrols, time);
        break;
    case kGroupFollows:
        if (FUN_0045e888(kGroupIfHasTargets, time)) {
            FUN_0045e6d1(kGroupFights, time);
            break;
        }
        if (FUN_0045e888(kGroupIfNever, time)) {
            FUN_0045e6d1(kGroupFollows, time);
            break;
        }
        if ((isNot = !FUN_0045e888(kGroupIfTaskGoesOn, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfNotThere, time))
            FUN_0045e6d1(kGroupState1004, time);
        break;
    case kGroupReturns:
        if (FUN_0045e888(kGroupIfHome, time))
            FUN_0045e6d1(kGroupLeaves, time);
        else if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        break;
    case kGroupPatrols:
        if (FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupGuards, time);
        else
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState8000:
        if ((isNot = !FUN_0045e888(kGroupIfTransport, time)))
            FUN_0045e6d1(kGroupIdle, time);
        else if (FUN_0045e888(kGroupIfTransportCame, time))
            FUN_0045e6d1(kGroupState2005, time);
        else if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupState3003, time);
        else if (!FUN_0045e888(kGroupIfTaskGoesOn, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState9001:
        if (!FUN_0045e888(kGroupIfNowhere, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    case kGroupState9002:
        if (FUN_0045e888(kGroupIfNoneAboard, time))
            FUN_0045e6d1(kGroupIdle, time);
        else
            FUN_0045e6d1(kGroupState2006, time);
        break;
    case kGroupAttacks:
        if (FUN_0045e888(kGroupIfHasTargets, time))
            FUN_0045e6d1(kGroupFights, time);
        else if (FUN_0045e888(kGroupIfAttackOver, time))
            FUN_0045e6d1(kGroupIdle, time);
        break;
    default:
        FUN_0045e6d1(kGroupIdle, time);
        break;
    }
    mNextUpdate = delay + time;
}

// (our name) whether a group could walk around a wall there
#define IsWayAround(passable, subSector) \
    ((passable).mIsPassable[(subSector)->mKind] == true && (subSector)->mKind != kPathAreaWall \
        && (subSector)->mKind != kPathAreaGate && (subSector)->mKind != kPathAreaBuilding)

bool EECPASGLand::FUN_00449c96()
{
    U2DRectangle<S32> area;
    std::vector<SubSectorPair> between;
    Passable_0061e60c passable;
    U2DPoint<S32> at;
    bool isClear = true;

    SPEND(18, mUnits.size());
    if (mUnknown234.GetX() == 0 && mUnknown234.GetY() == 0) {
        if (mWay.size() == 0)
            return true;
        mUnknown234 = (*mWay.begin()).mTile;
    }

    EEAIPathSubSector *goal = DAT_00917bc8.GetSubSectorAt(mUnknown234);

    if (goal == NULL)
        return true;
    FUN_0045a524(at, true, true);

    EEAIPathSubSector *here = DAT_00917bc8.GetSubSectorAt(at);

    if (here == NULL)
        return true;
    isClear = here == goal;
    if (isClear)
        return isClear;
    if (!FUN_00448564(goal)) {
        passable = mPassable;
        passable.mIsPassable[kPathAreaWall] = false;
        passable.mIsPassable[kPathAreaGate] = false;
        if (here->FUN_0041e7c3(goal)) {
            isClear = here->FUN_0042eae8(goal, passable);
            if (isClear)
                return isClear;
            here->FUN_0042e988(goal->mID, between);
            isClear = true;
            for (S32 i = between.size() - 1; i >= 0 && isClear == true; i--) {
                if (FUN_00448564(between.begin()[i].first)) {
                    isClear = false;
                    if (IsWayAround(mPassable, between.begin()[i].second))
                        isClear = true;
                    else {
                        mUnknown234 = between.begin()[i].first->mCenter;
                        continue;
                    }
                }
                if (FUN_00448564(between.begin()[i].second)) {
                    isClear = false;
                    if (IsWayAround(mPassable, between.begin()[i].first))
                        isClear = true;
                    else
                        mUnknown234 = between.begin()[i].second->mCenter;
                }
            }
        } else {
            EERouteFactors factors(0.0f);
            EEAIGPGModifierLandWallAvoider *modifier;
            EEAutoPathRequest *request;

            factors.FUN_0044e4aa(1.0f);
            if (mPassable.mIsPassable[kPathAreaDeepWater] == true)
                factors.mGate = 0.0f;
            modifier = new EEAIGPGModifierLandWallAvoider(this, 0, 0, false, factors);
            request = FUN_0045bc05(at, goal->mCenter, 10, modifier);
            if (request == NULL || !request->mIsDone || request->mWay.size() == 0)
                isClear = true;
            else {
                DAT_00917bc8.GetSubSectorAt(request->mWay.back());

                EEAIPathSubSector *previous = here;

                isClear = true;
                for (S32 i = 0; i < (S32)request->mWay.size() && isClear == true; i++) {
                    goal = DAT_00917bc8.GetSubSectorAt(request->mWay.begin()[i]);
                    isClear = !FUN_00448564(goal);
                    if (isClear) {
                        between.clear();
                        if (previous->FUN_0041e7c3(goal) && previous != goal) {
                            previous->FUN_0042e988(goal->mID, between);
                            for (S32 j = between.size() - 1; j >= 0 && isClear == true; j--) {
                                if (FUN_00448564(At(between, j).first)) {
                                    isClear = false;
                                    if (IsWayAround(mPassable, At(between, j).second))
                                        isClear = true;
                                    else {
                                        mUnknown234 = At(between, j).first->mCenter;
                                        continue;
                                    }
                                }
                                if (FUN_00448564(At(between, j).second)) {
                                    isClear = false;
                                    if (IsWayAround(mPassable, At(between, j).first))
                                        isClear = true;
                                    else
                                        mUnknown234 = At(between, j).second->mCenter;
                                }
                            }
                        }
                    } else
                        mUnknown234 = goal->mCenter;
                    previous = goal;
                }
            }
            if (request != NULL) {
                request->Dereference();
                modifier->Dereference();
            }
        }
        if (isClear)
            return isClear;
    }

    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(mUnknown234);

    if (tile == NULL || !tile->FUN_0044e46e(mPlayer))
        isClear = true;
    else {
        S32 reach = mReach;

        area = mBounds;
        if (reach >= 20)
            reach = 20;
        area.FUN_0041da0d(reach, true);
        isClear = !area.FUN_0040ddc6(mUnknown234);
    }
    return isClear;
}

bool EECPASGLand::FUN_0044a450(U32 time)
{
    std::vector<SubSectorPair> between;
    Passable_0061e60c passable;
    U2DPoint<S32> at;
    U2DPoint<S32> next;
    U32 count = mWay.size() > 3 ? 3 : mWay.size();
    bool isSo;

    if (mUnknown234.GetX() == 0 && mUnknown234.GetY() == 0)
        isSo = false;
    else {
        isSo = true;
        if (time > mUnknown244) {
            EEAIPathSubSector *goal = NULL;

            for (U32 i = 0; i < count; i++) {
                EEAIPathSubSector *there = DAT_00917bc8.GetSubSectorAt((*(mWay.begin() + i)).mTile);

                if (there != NULL && !FUN_00448564(there)) {
                    next = (*(mWay.begin() + i)).mTile;
                    goal = there;
                    break;
                }
            }
            if (goal == NULL) {
                goal = DAT_00917bc8.GetSubSectorAt(mTask.mLocation.mTile);
                next = mTask.mLocation.mTile;
            }
            if (goal != NULL) {
                FUN_0045a524(at, true, true);

                EEAIPathSubSector *previous = DAT_00917bc8.GetSubSectorAt(at);

                if (previous != NULL) {
                    isSo = previous != goal;
                    if (isSo) {
                        EERouteFactors factors(0.0f);
                        EEAIGPGModifierLandWallAvoider *modifier;
                        EEAutoPathRequest *request;

                        factors.FUN_0044e4aa(1.0f);
                        if (mPassable.mIsPassable[kPathAreaDeepWater] == true)
                            factors.mGate = 0.0f;
                        modifier = new EEAIGPGModifierLandWallAvoider(this, 0, 0, false, factors);
                        request = FUN_0045bc05(at, next, 12, modifier);
                        if (request != NULL) {
                            if (request->mIsDone && request->mWay.size() > 0) {
                                DAT_00917bc8.GetSubSectorAt(request->mWay.back());
                                isSo = false;
                                for (S32 k = 0; k < (S32)request->mWay.size() && !isSo; k++) {
                                    goal = DAT_00917bc8.GetSubSectorAt(request->mWay[k]);
                                    isSo = FUN_00448564(goal);
                                    if (isSo)
                                        isSo = DAT_00917bc8.GetSubSectorAt(mUnknown234) == goal;
                                    if (!isSo) {
                                        between.clear();
                                        if (previous->FUN_0041e7c3(goal) && previous != goal) {
                                            previous->FUN_0042e988(goal->mID, between);
                                            for (S32 j = between.size() - 1; j >= 0 && !isSo; j--) {
                                                if (FUN_00448564(At(between, j).first)) {
                                                    isSo = DAT_00917bc8.GetSubSectorAt(mUnknown234) == At(between, j).first;
                                                    if (isSo) {
                                                        if (IsWayAround(mPassable, between[j].second))
                                                            isSo = false;
                                                        if (isSo)
                                                            continue;
                                                    }
                                                }
                                                if (FUN_00448564(At(between, j).second)) {
                                                    isSo = DAT_00917bc8.GetSubSectorAt(mUnknown234) == At(between, j).second;
                                                    if (isSo && IsWayAround(mPassable, between[j].first))
                                                        isSo = false;
                                                }
                                            }
                                        }
                                    }
                                    previous = goal;
                                }
                            }
                            request->Dereference();
                            modifier->Dereference();
                        }
                    }
                }
            }
            mUnknown244 = time + 5000;
        }
    }
    return isSo;
}

bool EECPASGLand::FUN_0044a9c5(const U2DPoint<S32> &tile)
{
    RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile);
    bool isGood;

    if (there == NULL || there->mTerrainType == kTerrainDeepWater || there->mTerrainType == kTerrainCliff)
        isGood = false;
#ifdef PORT
    else if (there->mTerrainType == kTerrainSpace)
        isGood = false;
#endif
    else {
        isGood = true;
        for (RTSTUnitList *entry = there->mFirstUnit; entry != NULL; entry = entry->mNext)
            if (((EEUnit *)entry->mUnit)->mClass->mField_37c || ((EEUnit *)entry->mUnit)->mClass->mField_208) {
                isGood = false;
                break;
            }
        if (isGood)
            for (S32 i = mBadPlaces.size() - 1; i >= 0 && isGood == true; i--)
                if (mBadPlaces[i] == tile)
                    isGood = false;
                else
                    isGood = true;
    }
    return isGood;
}

S32 EECPASGLand::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 number = 0;
    U32 count = 0;
    EECPILocation unused;
    bool isSearching = false;

    if (major == 0 && minor < 0xe3) {
        result = EECPAttackSubGroup::FUN_0045cfea(major, minor, file);
        if (result == 0)
            result = mUnknown1f4.FUN_0047c5f9(major, minor, file);
        if (result == 0)
            result = mMeeting.FUN_0047c5f9(major, minor, file);
        number = 0;
        if (result == 0) {
            result = file.Read(number);
            mTransport = (EECPASGTransport *)number;
        }
        if (result == 0)
            result = file.Read(mUnknown240);
        if (result == 0)
            result = file.Read(isSearching);
        if (result == 0)
            result = mEmbark.Load(file);
        if (result == 0)
            result = mLand.Load(file);
    } else {
        result = EECPAttackSubGroup::FUN_0045cfea(major, minor, file);
        if (result == 0)
            result = mUnknown1f4.FUN_0047c5f9(major, minor, file);
        if (result == 0)
            result = mMeeting.FUN_0047c5f9(major, minor, file);
        number = 0;
        if (result == 0) {
            result = file.Read(number);
            mTransport = (EECPASGTransport *)number;
        }
        if (result == 0)
            result = file.Read(mUnknown240);
        if (result == 0)
            result = file.Read(isSearching);
        if (result == 0)
            result = mEmbark.Load(file);
        if (result == 0)
            result = mLand.Load(file);
        count = 0;
        result = file.Read(count);
        mBadPlaces.resize(count);
        for (U32 i = 0; i < count; i++)
            if (result == 0) {
                result = mBadPlaces[i].mTile.Load(file);
                if (result == 0)
                    result = file.Read(mBadPlaces[i].mUntil);
            }
    }
    if (isSearching && !mUnits.empty())
        mState = kGroupState1004;
    return result;
}

bool EECPASGLand::FUN_0044ac8e(std::vector<EEComplexUnit *> &transports)
{
    std::vector<TransportLoad> loads;
    std::vector<EEComplexUnit *> units;
    std::vector<EEComplexUnit *> left;
    EECPAGOrder order;
    U2DPoint<S32> meeting;
    std::vector<EEComplexUnit *>::iterator at;
    bool isAny = false;
    S32 i;

    if (mTransport != NULL && transports.size() > 0) {
        for (i = mUnits.size() - 1; i >= 0; i--)
            if (!mUnits.begin()[i]->FUN_004447a1()) {
                EEComplexUnit *unit = mUnits.begin()[i]->mUnit;

                if (unit->mUnknown1d8 == NULL && unit->mTileX != kOffTheMap)
                    units.push_back(unit);
            }

        EEComplexUnit *transport = transports.back();

        dynamic_cast<EEUCTransport *>(transport->GetClass())->FUN_0060a1fe(&units, transport, &left);
        for (i = transports.size() - 1; i >= 0; i--) {
            loads.push_back(TransportLoad());

            TransportLoad &load = loads.back();

            load.mTransport = transports.begin()[i];
            load.FUN_00448929();
            while (!units.empty()) {
                if (units.back()->mUnknown1d8 == NULL) {
                    if (units.back()->mClass->mField_1ac + load.mSize > load.mTransport->mClass->mField_1b0)
                        break;
                    load.mUnits.push_back(units.back());
                    load.mSize += units.back()->mClass->mField_1ac;
                }
                units.pop_back();
            }
            if (units.empty())
                break;
        }
        while (!units.empty()) {
            left.push_back(units.back());
            units.pop_back();
        }
    }
    for (i = loads.size() - 1; i >= 0; i--) {
        TransportLoad &load = At(loads, i);

        if (load.mUnits.size() > 0) {
            isAny = true;

            EEUGLoadTransport *goal = new EEUGLoadTransport(load.mTransport, load.mUnits, true);

            if (!FUN_0045cbea(load.mTransport, goal, false, kGroupState8000))
                delete goal;
            meeting = goal->mLoadableUnitRendezvousTile;
            for (at = load.mUnits.begin(); at != load.mUnits.end(); ++at) {
                EEComplexUnit *unit = *at;
                EEUnitGoal *copy = goal->FUN_0060a9cf();

                if (!FUN_0045cbea(unit, copy, false, kGroupState8000))
                    delete copy;
            }
        } else
            meeting = load.mTransport->GetTilePoint();
    }
    for (at = left.begin(); at != left.end(); ++at) {
        EEComplexUnit *unit = *at;
        EEUnitGoal *goal = new EEUGLocation(GE2DPoint((KEPT)meeting.GetX(), (KEPT)meeting.GetY()), true, true, false, 0.0f, false, 0);

        if (!FUN_0045cbea(unit, goal, false, kGroupState8000))
            delete goal;
    }
    if (left.size() > 0) {
        order.mKind = kOrderSplit;
        order.FUN_00441f22(this);
        order.mIsSet = true;
        mGroup->mOrders.push_back(order);
    }
    if (isAny)
        mUnknown240 = 1;
    return isAny;
}

void EECPASGLand::FUN_0045d53b(const EECPILocation &place)
{
    FUN_00446d64();
    EECPAttackSubGroup::FUN_0045d53b(place);
}

#ifdef PORT
#define IF_BY_SPACE , isBySpace
bool EECPASGLand::FUN_0044b11b(bool isBySpace)
#else
#define IF_BY_SPACE
bool EECPASGLand::FUN_0044b11b()
#endif
{
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    std::vector<U16> continents;
    U2DPoint<S32> best;
    U2DPoint<S32> found;
    U2DPoint<S32> here;
    bool isDone = false;

    if (transport != NULL && transport->FUN_0045a524(here, true, true)) {
        EEAIContinent *continent = DAT_00917bc8.IsOnMap(here.GetX(), here.GetY())
            ? DAT_00917bc8.FUN_0041c537(here.GetX(), here.GetY()) : NULL;
        S32 nearest = 0;

        if (continent != NULL) {
            if (continent->mKind != kContinentLand) {
                DAT_00917bc8.FUN_0042559f(continents, continent->mNumber);
                for (S32 i = continents.size() - 1; i >= 0; i--) {
                    EEAIContinent *land = DAT_00917bc8.FUN_0042c48a(At(continents, i));

                    if (land != NULL && land->mKind == kContinentLand && FUN_00448943(land, continent, here, found IF_BY_SPACE)
                        && (nearest == 0 || found.DistanceToSquared(here) < nearest)) {
                        best = found;
                        nearest = found.DistanceToSquared(here);
                    }
                }
                if (nearest != 0) {
                    mMeeting = EECPILocation(best);
                    transport->FUN_0045e6d1(kGroupState8003, gPhysicsThread->mTime);
                    isDone = true;
                }
            } else if (FUN_00448943(continent, continent, here, found IF_BY_SPACE)) {
                mMeeting = EECPILocation(found);
                transport->FUN_0045e6d1(kGroupState8003, gPhysicsThread->mTime);
                isDone = true;
            }
        }
    }
    return isDone;
}

bool EECPASGLand::FUN_0044b30d()
{
    std::vector<std::pair<S32, float> > ways;
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEComplexUnit *> units;
    U2DPoint<S32> at;
    U2DPoint<S32> there;
    U2DPoint<S32> old(mMeeting.mTile);
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    EEAIContinent *continent = DAT_00917bc8.GetContinentOf(mTask.mLocation.mTile);
    bool isFound = false;
    bool isLooking = true;
    S32 i;

    SPEND(23, mUnits.size());
    if (transport != NULL) {
        bool isNew = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mMeeting.mTile) == NULL || !FUN_0044a9c5(mMeeting.mTile);

        if (FUN_0045a524(at, true, false) && isNew && continent != NULL) {
            ways.reserve(8);
            ways.push_back(std::pair<S32, float>(kLandAtFarm, 0.2f));
            ways.push_back(std::pair<S32, float>(kLandAnywhere, 0.2f));
            FUN_0044dae0(ways.begin(), ways.end());

            EECPIntelligencePlayerFile *file = FUN_0044e55f();

            if (file != NULL)
                while (ways.size() > 0 && isLooking == true) {
                    float chance = gPhysicsThread->GetRandomPart();

                    switch (ways.back().first) {
                    case kLandAtFarm:
                        if (chance <= ways.back().second) {
                            file->FUN_0047d1c0(continent->mNumber, units);
                            for (i = units.size() - 1; i >= 0; i--)
#ifdef PORT
                                if (units.begin()[i]->mClass->mIndex == kUnitFarm
                                    || units.begin()[i]->mClass->mIndex == kRoboticFarm) {
#else
                                if (units.begin()[i]->mClass->mIndex == kUnitFarm) {
#endif
                                    mMeeting.mArea = continent->mID;
                                    mMeeting.mKind = kAreaContinent;
                                    mMeeting.mTile = units.begin()[i]->GetTilePoint();
                                    isLooking = false;
                                    break;
                                }
                        }
                        break;
                    case kLandAnywhere:
#ifdef PORT
                        if (continent->mKind != kContinentWater && continent->mKind != kContinentSpace)
#else
                        if (continent->mKind != kContinentWater)
#endif
                            for (i = 15; i >= 0; i--) {
                                there = continent->FUN_004115b4();
                                if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(there) != NULL && FUN_0044a9c5(there)) {
                                    mMeeting.mArea = continent->mID;
                                    mMeeting.mKind = kAreaContinent;
                                    mMeeting.mTile = there;
                                    isLooking = false;
                                    break;
                                }
                            }
                        break;
                    }
                    ways.pop_back();
                }
            if (isLooking) {
                tiles = continent->mShore;
                std::sort(tiles.begin(), tiles.end(), Farther_0044d9fa(at));
                while (!tiles.empty() && !FUN_0044a9c5(tiles.back()))
                    tiles.pop_back();
                mMeeting.mArea = continent->mID;
                mMeeting.mKind = kAreaContinent;
                if (!tiles.empty())
                    mMeeting.mTile = tiles.back();
                else {
                    mMeeting.mTile = continent->FUN_00411423(at);
                    if (!FUN_0044a9c5(mMeeting.mTile)) {
                        // the same tile each time
                        for (i = 15; i >= 0 && !isFound; i--) {
#ifdef PORT
                            if (IsFixed(kFixLandingsTryOtherTiles))
                                mMeeting.mTile = continent->FUN_004115b4();
                            else
#endif
                            mMeeting.mTile = continent->FUN_00411423(at);
                            isFound = FUN_0044a9c5(mMeeting.mTile);
                        }
                        if (!isFound) {
                            mTask.mUnknown30 = false;

                            EEAIContinent *other = dynamic_cast<EEAIContinent *>(
                                (EEAIArea *)DAT_00917bc8.FUN_00426168(kContinentLand, gPhysicsThread->mRandom));

                            mTask.mLocation = other != NULL ? EECPILocation(other->FUN_004115b4()) : EECPILocation(mUnknowne4);
                            mMeeting = EECPILocation(mTask.mLocation.mTile);
                        }
                    }
                }
            }
        }
    }
    return !(mMeeting.mTile == old);
}

#ifdef PORT
bool EECPASGLand::FUN_0044b87d(bool isBySpace)
#else
bool EECPASGLand::FUN_0044b87d()
#endif
{
    U2DPoint<S32> land;
    U2DPoint<S32> old(mMeeting.mTile);
    U2DPoint<S32> at;
    U2DPoint<S32> nearest;
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    U16 here = FUN_0045c5f0();
    U16 there = DAT_00917bc8.GetContinentAt(mTask.mLocation.mTile);
    bool isNew = false;
    bool isHurt = false;

    SPEND(5, mUnits.size());
    if (transport != NULL) {
        if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mMeeting.mTile) == NULL)
            isNew = true;
        if (!FUN_0045a524(at, true, false))
            mMeeting = mUnknowne4;
        else {
            if (!isNew) {
                if (mLand.GetX() != 0 || mLand.GetY() != 0 || gPhysicsThread->GetRandomPart() > kChanceOfShore) {
                    isHurt = FUN_0045abc1(NULL) >= kHurtShare;
                    if (isHurt) {
#ifdef PORT
                        FUN_0044b11b(isBySpace);
#else
                        FUN_0044b11b();
#endif
                        return !(mMeeting.mTile == old);
                    }
                } else {
                    EEAIContinent *continent = DAT_00917bc8.FindContinent(there);

                    if (continent == NULL || continent->mHull.FUN_0040dda4(at))
                        isNew = true;
                    else {
                        nearest = continent->mHull.GetClosestPoint(at);
                        if (nearest.DistanceToSquared(at) <= 36)
                            isNew = true;
                    }
                }
                if (!isNew) {
                    if (!(mMeeting.mTile == old))
                        return !(mMeeting.mTile == old);
                    for (S32 i = transport->FUN_00409870() - 1; i >= 0; i--) {
                        EEComplexUnit *unit = transport->FUN_004098ac(i)->mUnit;

                        if (unit->GetState() == kStateIdle && unit->FUN_0042e347() != 0 && DAT_00917d00.FUN_004a151c(unit)
                            && !DAT_00917d00.FUN_004a14ce(unit)) {
                            isNew = true;
                            break;
                        }
                    }
                    if (!isNew)
                        return !(mMeeting.mTile == old);
                    if (isHurt) {
#ifdef PORT
                        FUN_0044b11b(isBySpace);
#else
                        FUN_0044b11b();
#endif
                        return !(mMeeting.mTile == old);
                    }
                }
            }

            EEAIContinent *shore = FUN_00447227(here, there, 3);

            if (shore != NULL) {
                land = mLand;
                if (FUN_00448943(shore, DAT_00917bc8.FUN_0042c48a(here), land, land IF_BY_SPACE)) {
                    mMeeting.mArea = shore->mID;
                    mMeeting.mKind = kAreaContinent;
                    mMeeting.mTile = land;
                } else if (here != there)
                    mMeeting.mTile = shore->FUN_00411423(at);
                else
                    mMeeting.mTile = shore->FUN_00411423(U2DPoint<S32>(mTask.mLocation.mTile));
                if (!FUN_0044a9c5(mMeeting.mTile)) {
                    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mMeeting.mTile);

                    if (tile != NULL)
                        for (RTSTUnitList *entry = tile->mFirstUnit; entry != NULL; entry = entry->mNext) {
                            EEUnit *unit = (EEUnit *)entry->mUnit;

                            if (unit->mClass->mIsInSet9 && mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)) {
                                mPlayer->mCombatManager->FUN_0046ff24(this);
                                break;
                            }
                        }
                    mTask.mUnknown30 = false;

                    EEAIContinent *other = dynamic_cast<EEAIContinent *>(
                        (EEAIArea *)DAT_00917bc8.FUN_00426168(kContinentLand, gPhysicsThread->mRandom));

                    mTask.mLocation = other != NULL ? EECPILocation(other->FUN_004115b4()) : EECPILocation(mUnknowne4);
                    mMeeting = EECPILocation(mTask.mLocation.mTile);
                }
            }
        }
    }
    return !(mMeeting.mTile == old);
}

void EECPASGLand::Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    Passable_0061e60c passable(mPassable);
    EERouteFactors factors(0.0f);

    FUN_0045b045(from, to, &factors.mForest);
    passable.mIsPassable[kPathAreaWall] = true;
    passable.mIsPassable[kPathAreaGate] = true;
    if (factors.mWater != 1.0f) {
        passable.mIsPassable[kPathAreaDeepWater] = true;
        passable.mIsPassable[kPathAreaShallow] = true;
        passable.mIsPassable[kPathAreaShallowNegative] = true;
        passable.mIsPassable[kPathAreaShallowPositive] = true;
        passable.mIsPassable[kPathAreaDeepNegative] = true;
        passable.mIsPassable[kPathAreaDeepPositive] = true;
    }
    if (factors.mCliff != 1.0f)
        passable.mIsPassable[kPathAreaCliff] = true;
    if (factors.mForest != 1.0f)
        passable.mIsPassable[kPathAreaForest] = true;
#ifdef PORT
    if (factors.Space() != 1.0f)
        passable.mIsPassable[kPathAreaSpace] = true;
#endif
    mWay.clear();
    FUN_0045a2a7();

    EEAIGPGModifierLandAttackSubGroupRoutePlanner *modifier = new EEAIGPGModifierLandAttackSubGroupRoutePlanner(
        this, DAT_00917bc8.GetContinentAt(from), DAT_00917bc8.GetContinentAt(to), factors.mCliff == 0.0f, factors);

    mSearch = DAT_00917d00.FUN_004a15e7(mPlayer->GetPlayerNumber(), from, to, passable, 2, -1, modifier, false);
    mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    modifier->Dereference();
}

void EECPASGLand::Slot184()
{
    std::vector<SubSectorPair> between;
    std::multimap<U16, SubSectorPair>::iterator pair;
    U2DPoint<S32> at;
    EEAIPathSubSector *subSector = NULL;
    U16 here = FUN_0045c5f0();
    EEAIContinent *last = NULL;
    S32 dropped = 0;
    bool isAfterGate = false;
    S32 i;

    mEmbark.SetXY(0, 0);
    mLand.SetXY(0, 0);
    mUnknown248 = false;
    if (mWay.size() > 0)
        last = DAT_00917bc8.GetContinentOf(mWay.back().mTile);
    for (i = 0; i < (S32)mWay.size(); i++) {
        EEAIPathSubSector *before = subSector;

        subSector = DAT_00917bc8.GetSubSectorAt(mWay[i].mTile);
        if (subSector == NULL)
            continue;

        EEAIContinent *continent = DAT_00917bc8.GetContinentOf(mWay[i].mTile);

        if (here == continent->mNumber || continent->mKind == kContinentLand || continent->mKind == kContinentOutside) {
            bool isDropped;

            if (subSector->mKind != kPathAreaLand && subSector->mKind != kPathAreaGate
                && !((S32)subSector->mKind > kPathAreaOutside && (S32)subSector->mKind <= kPathAreaDeepNegative))
                continue;
            if (i == 0 || i >= (S32)mWay.size() - 2)
                continue;
            if (subSector->mKind == kPathAreaGate) {
                EEComplexUnit *gate = subSector->FUN_0042e814();

                isDropped = gate != NULL && !mPlayer->IsEnemy((EEPlayer *)gate->mPlayer);
                if (isDropped)
                    isAfterGate = true;
            } else if (mTask.mUnknown2c == 3 || mTask.mUnknown28 == kTaskGuardPlace)
                isDropped = dropped < 7;
            else {
                isDropped = isAfterGate;
                isAfterGate = false;
            }
            if (isDropped) {
                if (before != NULL) {
                    between.clear();
                    subSector->FUN_0042e988(before->mID, between);
                    for (S32 j = between.size() - 1; j >= 0 && isDropped == true; j--)
                        if (FUN_00448471(between[j].first) || FUN_00448471(At(between, j).second))
                            isDropped = false;
                } else
                    for (pair = subSector->mBetween.begin(); pair != subSector->mBetween.end() && isDropped == true; ++pair)
                        if (FUN_00448471((*pair).second.first) || FUN_00448471((*pair).second.second))
                            isDropped = false;
            }
            if (isDropped) {
                mWay.erase(mWay.begin() + i);
                i--;
                dropped++;
            } else
                dropped = 0;
        } else if ((continent->mKind == kContinentWater && mPassable.mIsPassable[kPathAreaDeepWater])
            || (continent->mKind == kContinentCliff && mPassable.mIsPassable[kPathAreaCliff]))
            continue;
#ifdef PORT
        else if (continent->mKind == kContinentSpace && mPassable.mIsPassable[kPathAreaSpace])
            continue;
#endif
        else {
            at = mWay[i].mTile;
            FUN_0044c1ec(at);

            std::deque<WayPart>::iterator rest = mWay.begin() + i;

            if (mTransport != NULL) {
                mEmbark = at;
                mLand = mWay.back().mTile;
                if (dynamic_cast<EECPASGAirTransport *>(mTransport) == NULL) {
                    for (; i < (S32)mWay.size(); i++) {
                        EEAIContinent *other = DAT_00917bc8.GetContinentOf(mWay[i].mTile);

                        if (other != continent && other->mKind == kContinentLand) {
                            mLand = mWay[i].mTile;
                            break;
                        }
                    }
                } else
                    for (; i < (S32)mWay.size(); i++)
                        if (DAT_00917bc8.GetContinentOf(mWay[i].mTile) == last) {
                            mLand = mWay[i].mTile;
                            break;
                        }
            } else
                mTask.mUnknown30 = false;
            mWay.erase(rest, mWay.end());
            break;
        }
    }
    if (mTransport != NULL)
        FUN_00447184();
}

void EECPASGLand::FUN_0044c1dc()
{
    if (mTransport != NULL)
        mTransport->FUN_00445838();
}

bool EECPASGLand::FUN_0044c1ec(const U2DPoint<S32> &tile)
{
    bool isDone = false;

    mUnknown1f4.mTile = tile;
    mTransport = mGroup->FUN_0045656e(this);

    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);

    if (transport != NULL) {
        transport->Reference();

        U32 left = FUN_00447a72();

        if (left != mUnits.size()) {
            isDone = true;
            if (left != 0) {
                mSplit = 1;
                FUN_0045bb4c(false);
            }
        } else
            mTask.mUnknown30 = false;
    } else {
        mTask.mUnknown30 = false;
        mTransport = NULL;
    }
    return isDone;
}

S32 EECPASGLand::FUN_0045da13(U32 major, U32 minor)
{
    S32 result = EECPAttackSubGroup::FUN_0045da13(major, minor);

    if (result == 0) {
        result = mUnknown1f4.FUN_0047c676(major, minor);
        if (result == 0)
            result = mMeeting.FUN_0047c676(major, minor);
    }
    if (mTransport != NULL) {
        EECPAttackSubGroup *transport = mGroup->mCommander->FUN_004512f3((U32)mTransport);

        if (transport != NULL) {
            transport->Reference();
            mTransport = dynamic_cast<EECPASGTransport *>(transport);
        } else
            mTransport = NULL;
    } else
        mTransport = NULL;
    return result;
}

S32 EECPASGLand::FUN_0045dc5c(U32 major, U32 minor, FSFile &file)
{
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    bool isSearching = false;
    U32 number = 0;
    U32 count = 0;
    S32 result = EECPAttackSubGroup::FUN_0045dc5c(major, minor, file);

    if (result == 0)
        result = mUnknown1f4.FUN_0047c680(major, minor, file);
    if (result == 0)
        result = mMeeting.FUN_0047c680(major, minor, file);
    number = transport != NULL ? transport->mNumber : 0;
    if (result == 0)
        result = file.Write(number);
    if (result == 0)
        result = file.Write(mUnknown240);
    isSearching = mSearch != NULL && FUN_0044e57e();
    if (result == 0)
        result = file.Write(isSearching);
    if (result == 0)
        result = mEmbark.Save(file);
    if (result == 0)
        result = mLand.Save(file);
    count = mBadPlaces.size();
    result = file.Write(count);
    for (U32 i = 0; i < count; i++)
        if (result == 0) {
            result = mBadPlaces[i].mTile.Save(file);
            if (result == 0)
                result = file.Write(mBadPlaces[i].mUntil);
        }
    return result;
}

void EECPASGLand::FUN_0044c4ab(EECPASGTransport *transport)
{
    if (transport != mTransport) {
        FUN_00447079();
        mTransport = transport;
        if (transport != NULL)
            dynamic_cast<EECPAttackSubGroup *>(transport)->Reference();
    }
}

bool EECPASGLand::FUN_0045e25a(U32)
{
    EECPILocation place;
    bool isSo = false;

    if (mTask.mUnknown28 == kTaskAttack && mTask.mUnknown30) {
        if ((mSearch == NULL || mSearch->mIsDone) && mWay.size() == 0) {
            FUN_0044e7cb(place);
            isSo = mTask.mLocation.mTile.DistanceToSquared(place.mTile) <= 64;
            if (!isSo && mState == kGroupState2004 && mLand.GetX() == 0 && mLand.GetY() == 0)
                isSo = true;
            if (isSo) {
                isSo = EEWorld::DAT_00918300.GetInfluence()->FUN_004446ef(FUN_004447b7()->mPlayerNumber, mTask.mLocation.mTile) != 0;
#ifdef PORT
                if (mPlayer->PlaysFair())
                    isSo = mPlayer->GetKnownStrength(FUN_004447b7()->mPlayerNumber, mTask.mLocation.mTile, 0) != 0;
#endif
                if (isSo) {
                    U16 continent = DAT_00917bc8.GetContinentAt(mTask.mLocation.mTile);

                    isSo = FUN_0045c5f0() == continent;
                }
            }
        } else
            isSo = false;
    }
    return isSo;
}

bool EECPASGLand::FUN_0044c5c9()
{
    U32 came = 0;
    bool isSo;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (unit->mWaypoints.size() < 7 || unit->GetState() == kStateIdle
            || (unit->GetState() >= kStateWaitForObstacleToClear && unit->GetState() <= kStatePostCollisionNextWaypoint))
            came++;
    }
    if (came != 0 && mUnits.size() > 4) {
        if ((KEPT)came / mUnits.size() >= kCameShare)
            isSo = true;
        else
            isSo = false;
    } else
        isSo = came == mUnits.size();
    return isSo;
}

bool EECPASGLand::FUN_0045edf6(U32 time)
{
    bool isDone = EECPAttackSubGroup::FUN_0045edf6(time);

    if (isDone)
        FUN_00446d64();
    return isDone;
}

bool EECPASGLand::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case kGroupIfWayFound:
        isSo = !FUN_0044e57e();
        if (mSearch != NULL) {
            isSo = mSearch->mIsDone;
            if (isSo)
                FUN_0045d663();
        } else
            mTask.mUnknown30 = false;
        break;
    case kGroupIfWayGoesOn:
        isSo = mUnknowncc.IsOnMap();
        break;
    case kGroupIfStopped:
        isSo = FUN_0045c762();
        break;
    case kGroupIfWallInWay:
        isSo = !FUN_00449c96();
        break;
    case kGroupIfWayDone:
        isSo = mWay.size() == 0;
        break;
    case kGroupIfTargetNear:
        isSo = FUN_0045c9ce();
        break;
    case kGroupIfAllAboard:
        isSo = FUN_00447a2a() == (S32)mUnits.size();
        break;
    case kGroupIfNoneAboard:
        isSo = !FUN_00447a2a();
        break;
    case kGroupIfAnyAboard:
        isSo = FUN_00447a2a() != 0;
        break;
    case kGroupIfTransport:
        if (mTransport != NULL) {
            EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);

            isSo = (transport->FUN_00409870() == 0 && transport->mUnknown188 != NULL) || transport->FUN_0045b1f7() != 0;
        }
        break;
    case kGroupIfRoom:
        isSo = FUN_00447013();
        break;
    case kGroupIfTransportCame:
        isSo = mTransport != NULL && dynamic_cast<EECPAttackSubGroup *>(mTransport)->FUN_00459aad();
        break;
    case kGroupIfBesideTransport:
        isSo = FUN_00448667();
        break;
    case kGroupIfMeetsElsewhere:
        isSo = FUN_00447184();
        break;
    case kGroupIfTransportIdle:
        isSo = FUN_0044c9b2();
        if (isSo) {
            mMeeting.Clear();
            FUN_00447184();
        }
        break;
    case kGroupIfWallDone:
        isSo = FUN_00446d69();
        break;
    case kGroupIfNowhere:
        isSo = FUN_0045c904().GetX() == kOffTheMap;
        break;
    case kGroupIfTransportTakesNone:
        isSo = FUN_00447a72() == (S32)mUnits.size();
        break;
    case kGroupIfCame:
        isSo = FUN_0044c5c9();
        break;
    case kGroupIfWallStill:
        isSo = FUN_0044a450(time);
        break;
    default:
        isSo = EECPAttackSubGroup::FUN_0045e888(condition, time);
        break;
    }
    return isSo;
}

bool EECPASGLand::FUN_0044c9b2()
{
    EECPAttackSubGroup *transport = dynamic_cast<EECPAttackSubGroup *>(mTransport);
    bool isSo = false;

    if (transport != NULL)
        for (S32 i = transport->FUN_00409870() - 1; i >= 0 && !isSo; i--) {
            EEComplexUnit *unit = transport->FUN_00409883(i);

            isSo = unit->FUN_0042e347() > 0 && unit->GetWaypointCount() == 0
                && (unit->mCurrentGoal == NULL || unit->GetState() == kStateReacquireGoal);
        }
    return isSo;
}

KEPT EECPASGLand::SlotA8()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardChokepointShare : 0.0f;
}

KEPT EECPASGLand::SlotAC()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardHighGroundShare : 0.0f;
}

KEPT EECPASGLand::SlotB0()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardContinentShare : 0.0f;
}

KEPT EECPASGLand::SlotB4()
{
    return mUnknown190 != NULL ? mUnknown190->mUnknownc28 : 0.0f;
}

void Passable_0061e60c::FUN_0044e4ba(const Passable_0061e60c &other)
{
    for (S32 i = kPassableCount - 1; i >= 0; i--)
        mIsPassable[i] = mIsPassable[i] && other.mIsPassable[i];
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
bool (IsLandTarget::*gIsLandTarget)(EEComplexUnit *) const = &IsLandTarget::operator();
#endif
