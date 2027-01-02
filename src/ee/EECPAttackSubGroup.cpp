#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "DbFamily.h"
#include "DeleteAll.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIPathSubSector.h"
#include "EECPAGOrder.h"
#include "EECPAttackCommander.h"
#include "EECPAttackFormation.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCombatManager.h"
#include "EECPIntelligence.h"
#include "EECPPersonnel.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEFOLocationScreen.h"
#include "EEGroup.h"
#include "EEInfluenceTable.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUGAttackUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#include "EEWorld.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/ComputerAttacks.h"
#endif

#include <algorithm>

// EEUnitSetManager's: which units have what they need against aircraft
const U32 kSetAntiAir = 0x60;
const U32 kSetAntiAirToo = 0x61;
const U32 kSetAntiAirForAll = 0x62;             // one of them does for the whole group

const S32 kMostReach = 20;
const S32 kEventArea = 5;          // TechData_005bd8cf::mKind of what hits an area
const S32 kFewWaypoints = 11;

// aircraft and anti-aircraft
const float kTowersRandomPart = 0.5f;           // how often it doesn't care, by chance
const float kTowersPerUnit = 0.15f;
const float kTowersLeast = 0.15f;
const float kTowersMost = 1.0f;
const float kAircraftRandomPart = 0.65f;        // the same for the enemy's aircraft
const float kAircraftPerUnit = 0.15f;
const float kAircraftLeast = 0.15f;
const float kAircraftMost = 1.0f;
const float kFast = 13.0f;                      // a unit with that speed has come to a stop with more waypoints left
const float kLeastPart = 0.01f;
const float kHalfTile = 0.5f;

// (our name) a unit, or what it's in
inline EEComplexUnit *GetOutermost(EEComplexUnit *unit) { return unit->mUnknown1d8 != NULL ? unit->mUnknown1d8 : unit; }

UMemoryPool<EECPASTargetUnit> EECPASTargetUnit::DAT_008cf5b0;

void EECPASTargetStats::FUN_00459373(EEComplexUnit *unit, bool)
{
    EEUnitClass *unitClass = unit->mClass;

    if (unitClass->mTerrain & kUnitInAir) {
        mInAir++;
        switch (unitClass->mField_224) {
        case 33:
            mUnknown1c++;
            mUnknown20++;
            break;
        case 14:
            mUnknown1c++;
            break;
        }
    } else if (unitClass->mTerrain & kUnitOnWater) {
        mOnWater++;
        if (unitClass->mFamily == 7)
            mSubmarines++;
    } else if (unitClass->mClassType == kClassBuilding) {
        mBuildings++;

        EETechTreeNode *node = unit->FUN_0040dce7();

        if (node != NULL && node->mData->mKind == kTechWonder)
            mWonders++;
    } else if (unitClass->mClassType == kClassLandCitizen || unitClass->mClassType == kClassNavalCitizen) {
        mUnknown24++;
        mUnknownc++;
    } else if (unitClass->mIsInSet38)
        mUnknown10++;
    else if (unitClass->mIsInSet71 || unitClass->mIsInSet6e)
        mUnknownc++;
    mAttack += unit->mUpgrade->mAttack;
    if (unit->mUnknown250 != 0)
        mHaveCalamity = true;
}

EECPAttackSubGroup::EECPAttackSubGroup(EECPAttackGroup *group, S32 kind)
{
    mNumber = group->mCommander->mPlayer->mCombatManager->TakeSubGroupNumber();
    mUnknown188 = NULL;
    mGroup = group;
    mPlayer = group->mCommander->mPlayer;
    mReach = 13;
    mCaution = 0.5f;
    mNextTargets = 0;
    mNextUpdate = 0;
    mSplitCount = 0;
    mUnknown1ac = 0;
    mUnknown1b0 = 0;
    mState = 0;
    mRole = kRoleNone;
    mSplit = 0;
    mKind = kind;
    mSearch = NULL;
    mUnknown190 = group->mCommander->mPlayer;
    mNextGuard = 0;
    mNextFollow = 0;
    mNextPlace = 0;
    mNextGo = 0;
    mGatherUntil = 0;
    mUnknown1dc = false;
    mUnknown1dd = false;
    mUnknown1de = false;
    mUnknown1df = false;
    mUnknown1e0 = false;
    mUnknown1e1 = true;

    bool isDone = EEWorld::DAT_00918300.mUnknownb98;
    U32 number = !isDone ? group->mTask.GetPlayerNumber() : 0;

    if (!isDone)
        mTask.mPlayer = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[number];
    mFormation = new EECPAttackFormation(this);
}

EECPAttackSubGroup::~EECPAttackSubGroup()
{
}

void EECPAttackSubGroup::FUN_0045973a(EEComplexUnit *unit)
{
    U2DRectangle<S32> area;
    U2DPoint<S32> tile;
    U2DPoint<S32> there;
    EECPAttackSubGroupUnit *made = NULL;

    SPEND(16, mUnits.size());
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mUnit == unit) {
            FUN_0045d7bb();
            return;
        }
    made = FUN_00455331(unit, this, false);
    made->Slot48();
    mUnits.push_back(made);
    FUN_0045aa2f();
    if (unit->mUnknown1d8 == NULL) {
        if (mState == 3004 && mUnknowncc.IsOnMap())
            tile = mUnknowncc.mTile;
        else
            FUN_0045a524(tile, true, false);

        EEUGLocation *goal = new EEUGLocation(tile.GetX() + 0.5f, tile.GetY() + 0.5f, 0.0f, true, true, false, 0.0f,
                                              false, 0);

        if (!FUN_0045cbea(unit, goal, 0, kStatePrepareToMove))
            delete goal;
#ifdef PORT
    } else if ((unit->mClass->mTerrain & kUnitInAir) || unit->mClass->mClassType == kClassSpaceFighter) {
#else
    } else if (unit->mClass->mTerrain & kUnitInAir) {
#endif
        if (mTask.mUnknown30 && mTask.mLocation.FUN_0044e547()) {
            FUN_0045d55b(made, mTask.mLocation, true);
        } else {
            S32 x = unit->mUnknown1d8->mTileX;
            S32 y = unit->mUnknown1d8->mTileY;

            if (DAT_00917bc8.IsOnMap(x, y)) {
                area.SetLeft(x);
                area.SetTop(y);
                area.SetBottomRight(U2DPoint<S32>(unit->mUnknown1d8->mTileX, unit->mUnknown1d8->mTileY));
                area.FUN_0041da0d(10, true);

                if (FUN_00633277(area, there, gPhysicsThread->mRandom,
                                 EEFOLocationScreenEnsureContinentAndPathOverlay(0, true), 10))
                    FUN_0045d55b(made, EECPILocation(there), true);
            }
        }
    }
    FUN_0045d7bb();
}

void EECPAttackSubGroup::FUN_00459980(std::vector<U32> &classes, std::vector<U32> &units, U16 area, S32 town)
{
    if (mUnknown188 != NULL) {
        mGroup->mCommander->mPersonnel->FUN_00482908(mUnknown188->mNumber);
        mUnknown188->Dereference();
    }

    EETown *where = NULL;

    if (town != 0)
        where = mPlayer->FUN_0055706e(town);
    if (where == NULL)
        mUnknown188 = mGroup->mCommander->mPersonnel->FUN_00482f68(classes, units, area);
    else
        mUnknown188 = mGroup->mCommander->mPersonnel->FUN_00483038(classes, units, town, where->mHull.GetCenter());
    if (mUnknown188 != NULL && mUnknown190->mCombatManager->mUnknown61)
        mUnknown188->mUntil = gPhysicsThread->mTime + 300000;
    if (mUnits.size() > 0)
        FUN_0045d7bb();
}

void EECPASTargetUnit::FUN_00459a53(U32 count, U32 maximumChunks)
{
    DAT_008cf5b0.SetSize(count, maximumChunks, 1);
}

void EECPAttackSubGroup::FUN_00459a68()
{
    mTargetStats.FUN_00459437();
    for (S32 i = mTargets.size() - 1; i >= 0; i--)
        mTargetStats.FUN_00459373(mTargets[i]->mUnit, true);
}

bool EECPAttackSubGroup::FUN_00459aad()
{
    return mUnits.size() > 0 || mUnknown188 == NULL || mUnknown188->mPart == 1.0f;
}

bool EECPAttackSubGroup::FUN_00459add()
{
    bool isSo;
    U32 count = 0;
    EEAIPathSector *sector = DAT_00917bc8.FUN_00425fd4(mUnknowne4.mTile);

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (sector == DAT_00917bc8.FUN_004612ce(unit) || unit->GetState() == 5000 || unit->GetWaypointCount() < kFewWaypoints)
            count++;
    }
    if (count == mUnits.size() || gPhysicsThread->mTime > mGatherUntil)
        isSo = true;
    else
        isSo = false;
    return isSo;
}

void EECPAttackSubGroup::FUN_00459b93(const EECPAGTask &task)
{
    mTask = task;
    if (mTask.GetPlayerNumber() == 0)
        mTask.mPlayer = mGroup->FUN_00461319();
    if (!mTask.mUnknown30) {
        mTask.mUnknown28 = 8;
        mTask.mLocation = mUnknowne4;
        mTask.mUnknown30 = true;
    }
    if (mTask.mUnknown24 == 0.0f)
        FUN_0045af8c();
    else
        SetCaution(mTask.mUnknown24);
    if (mUnits.size() > 0 && mState != kGroupState2006)
        FUN_0045e6d1(0, gPhysicsThread->mTime);
}

void EECPAttackSubGroup::FUN_00459c62(U32 time)
{
    EECPILocation place;

    FUN_0044e7cb(place);
    if (!place.FUN_0047c59b(mTask.mLocation))
        FUN_0045d53b(mTask.mLocation);
}

void EECPAttackSubGroup::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
    EEUnitGoal *goal = NULL;
    U32 state;

    if (target->mUnknown1d8 != NULL)
        target = target->mUnknown1d8;

    bool isPriest = unit->mUnit->mClass->mConversionPercent != 0.0f;

    if (!unit->FUN_004447a1()) {
        unit->SetTarget(target);
        if (!isPriest)
            state = kStateInitialAttackState;
        else {
            state = kStateConvertEnemyUnit;
            if (target->mClass->mField_245)
                return;
        }
#ifdef PORT
        EEUGAttackUnit *attack = new EEUGAttackUnit(unit->mUnit, target, true);

        attack->mConquest40 = ConvertsTarget(unit->mUnit, target);
        if (FUN_0045cbea(unit->mUnit, attack, 0, state))
            UseSpecialAttack(unit->mUnit, target);
        else
            delete attack;
#else
        goal = new EEUGAttackUnit(unit->mUnit, target, true);

        if (!FUN_0045cbea(unit->mUnit, goal, 0, state))
            delete goal;
#endif
        if (from.GetX() != 0 || from.GetY() != 0) {
            goal = new EEUGLocation(GE2DPoint(from.GetX() + 0.5f, from.GetY() + 0.5f), true, true, false, 0.0f, false, 0);
            if (!FUN_0045cbea(unit->mUnit, goal, 1, kStatePrepareToMove))
                delete goal;
        }
    }
}

void EECPAttackSubGroup::FUN_00459de3()
{
    typedef std::multimap<S32, EETown *> Nearest;
    Nearest nearest;
    U2DPoint<S32> tile;
    U2DPoint<S32> there;
    bool isFound = false;

    FUN_0045a524(tile, true, false);

    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
    EETown *town = mPlayer->FUN_0055691a(tile, there);

    if (town != NULL && !town->FUN_0040dd2e(tile)) {
        nearest.insert(std::make_pair(tile.DistanceToSquared(there), town));
        for (S32 i = mPlayer->mAllies.size() - 1; i >= 0; i--)
            if (mPlayer->GetAlly(i) != NULL && mPlayer->mAllies[i] != mPlayer) {
                there.SetXY(0, 0);
                // the computer player's own towns again, not the ally's
#ifdef PORT
                town = mPlayer->GetAlly(i)->FUN_0055691a(tile, there);
#else
                town = mPlayer->FUN_0055691a(tile, there);
#endif

                if (town != NULL && !town->FUN_0040dd2e(tile))
                    nearest.insert(std::make_pair(tile.DistanceToSquared(there), town));
            }
    }
    isFound = nearest.size() > 0;
    if (isFound) {
        tile = (*nearest.begin()).second->FUN_004115b4();
        if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile) != NULL) {
            mTask.mLocation = EECPILocation(tile);
            FUN_0045d53b(mTask.mLocation);
        } else
            isFound = false;
    }
    if (!isFound) {
        mTask.mUnknown30 = false;
        if (continent != NULL) {
            tile = continent->FUN_004115b4();
            FUN_0045d53b(EECPILocation(tile));
        }
    }
}

void EECPAttackSubGroup::FUN_0045a012(EECPAttackSubGroupUnit *unit)
{
    unit->FUN_00406d8f();
}

void EECPAttackSubGroup::FUN_0045a01e(bool isOver)
{
    mUnknown1df = isOver;
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EECPAttackSubGroupUnit *unit = mUnits[i];

        if (unit->mUnit != NULL && unit->mUnit->mHitPoints > 0)
            unit->mUnknown82 = isOver;
    }
}

U2DPoint<S32> EECPAttackSubGroup::FUN_0045a065(bool isOne)
{
    std::vector<U2DPoint<S32> > points;
    U2DPoint<S32> middle;

    points.reserve(FUN_00409870());
    for (S32 i = FUN_00409870() - 1; i >= 0; i--) {
        EEComplexUnit *unit = GetOutermost(FUN_00409883(i));

        if (unit->mTileX != kOffTheMap)
            points.push_back(U2DPoint<S32>(unit->GetTilePoint()));
    }
    if (points.size() > 0)
        middle = FUN_00409065(points, isOne);
    return middle;
}

bool EECPAttackSubGroup::FUN_0045a11d()
{
    EECPILocation place(mTask.mLocation);
    bool isFound = false;

    if (mTask.mUnknown30) {
        EEAIArea *area = DAT_00917bc8.FUN_004111f6(mTask.mLocation.mArea);

        if (area != NULL) {
            place.mTile = area->FUN_004115b4();
            if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(place.mTile) != NULL) {
                U32 now;

                mTask.mLocation = place;
                now = gPhysicsThread->mTime;
                mNextGuard = now + gPhysicsThread->FUN_005531c2(6000, 35000);
            }
        }
    }
    return isFound;
}

void EECPAttackSubGroup::FUN_0045a1b0()
{
    delete mFormation;
    mFormation = NULL;
    if (mSearch != NULL) {
        DAT_00917d00.FUN_004a351e(mSearch);
        mSearch->Dereference();
        mSearch = NULL;
    }
    FUN_0045eba5();
    FUN_0045a238();
    if (mUnknown188 != NULL) {
        mGroup->mCommander->mPersonnel->FUN_00482908(mUnknown188->mNumber);
        mUnknown188->Dereference();
        mUnknown188 = NULL;
    }
}

void EECPAttackSubGroup::FUN_0045a238()
{
    S32 i;

    for (i = mTargets.size() - 1; i >= 0; i--)
        EECPASTargetUnit::FUN_0045b4cb(mTargets[i]);
    mTargets.clear();
    for (i = mLesserTargets.size() - 1; i >= 0; i--)
        EECPASTargetUnit::FUN_0045b4cb(mLesserTargets[i]);
    mLesserTargets.clear();
}

void EECPAttackSubGroup::FUN_0045a2a7()
{
    if (mSearch != NULL) {
        if (!mSearch->mIsDone)
            DAT_00917d00.FUN_004a351e(mSearch);
        mSearch->Dereference();
        mSearch = NULL;
    }
}

KEPT EECPAttackSubGroup::FUN_0045a2da()
{
    SPEND(14, mUnits.size());
    EEUnitSet *antiAir = DAT_00917570.FUN_0040dd73(kSetAntiAir);
    EEUnitSet *antiAirToo = DAT_00917570.FUN_0040dd73(kSetAntiAirToo);
    EEUnitSet *antiAirForAll = DAT_00917570.FUN_0040dd73(kSetAntiAirForAll);
    KEPT part = 1.0f;
    float count = 0.0f;

    if (mUnits.size() > 0) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i]->mUnit;

            if (!(unit->mClass->mTerrain & kUnitInAir)) {
                if ((!antiAirToo->FUN_0042e394() && antiAirToo->FUN_0052bfa4(unit->mClass->mIndex))
                    || antiAir->FUN_0052bfa4(unit->mClass->mIndex))
                    count += 1.0f;
                if (antiAirForAll->FUN_0052bfa4(unit->mClass->mIndex)) {
                    count = (KEPT)mUnits.size();
                    break;
                }
            } else
                count += 1.0f;
        }
        part = (mUnits.size() - count) / mUnits.size();
        if (!mTask.mUnknown30 || (mTask.mUnknown2c != 3 && mTask.mUnknown28 != 10 && part != 0.0f)) {
            if (count != 0.0f) {
                part -= kAircraftPerUnit * count;
                if (kLeastPart > part)
                    part = kLeastPart;
            } else if (gPhysicsThread->GetRandomPart() >= kAircraftRandomPart)
                part = gPhysicsThread->FUN_005531a8(kAircraftLeast, kAircraftMost);
#ifdef PORT
            else
                part = (float)part;
#endif
        }
    }
    return part;
}

bool EECPAttackSubGroup::FUN_0045a524(U2DPoint<S32> &tile, bool withLocked, bool isNow)
{
    std::vector<EEComplexUnit *> found;
    U2DPoint<S32> middle;
    U2DPoint<S32> at;
    EEComplexUnit *unit = NULL;
    bool isStarted = false;
    bool isHere = true;
    S32 i;
    S32 tries = 0;

    tile.SetXY(0, 0);
    if (mUnits.size() > 0 && (isNow || gPhysicsThread->mTime >= mNextPlace)) {
        mBounds.Clear();
        found.reserve(mUnits.size());
        for (; found.size() == 0 && tries < 2; tries++)
            for (i = mUnits.size() - 1; i >= 0; i--)
                if (tries == 1 || !mUnits[i]->FUN_004447a1()) {
                    unit = mUnits[i]->mUnit;
                    if (unit->mUnknown1d8 != NULL)
                        unit = unit->mUnknown1d8;
                    found.push_back(unit);
                    if (unit->mTileX != kOffTheMap) {
                        if (isStarted == true)
                            mBounds.Extend(U2DPoint<S32>(unit->mTileX, unit->mTileY));
                        else {
                            mBounds.SetBottom(unit->mTileY);
                            mBounds.SetTop(unit->mTileY);
                            mBounds.SetLeft(unit->mTileX);
                            mBounds.SetRight(unit->mTileX);
                            isStarted = true;
                        }
                    } else if (unit->mUnknown124.GetX() == 0.0f && unit->mUnknown124.GetY() == 0.0f)
                        found.pop_back();
                    else if (isStarted == true)
                        mBounds.Extend(U2DPoint<S32>(UMFloor(unit->mUnknown124.GetX()), UMFloor(unit->mUnknown124.GetY())));
                    else {
                        mBounds.SetBottom(UMFloor(unit->mUnknown124.GetY()));
                        mBounds.SetTop(UMFloor(unit->mUnknown124.GetY()));
                        mBounds.SetLeft(UMFloor(unit->mUnknown124.GetX()));
                        mBounds.SetRight(UMFloor(unit->mUnknown124.GetX()));
                        isStarted = true;
                    }
                }
        if (found.size() > 0) {
            mBounds.FUN_0045f734(middle);
            mNextPlace = gPhysicsThread->mTime + 5000;
            unit = found.back();
            if (unit->mUnknown1d8 != NULL)
                unit = unit->mUnknown1d8;
            if (unit->mTileX != kOffTheMap)
                tile.SetXY(unit->mTileX, unit->mTileY);
            else
                tile.SetXY(UMFloor(unit->mUnknown124.GetX()), UMFloor(unit->mUnknown124.GetY()));

            S32 least = middle.DistanceToSquared(tile);

            if (least != 0)
                for (i = found.size() - 2; i >= 0; i--) {
                    unit = found[i];
                    if (unit->mUnknown1d8 != NULL)
                        unit = unit->mUnknown1d8;
                    if (unit->mTileX != kOffTheMap)
                        at.SetXY(unit->mTileX, unit->mTileY);
                    else
                        at.SetXY(UMFloor(unit->mUnknown124.GetX()), UMFloor(unit->mUnknown124.GetY()));

                    S32 distance = middle.DistanceToSquared(at);

                    if (distance < least) {
                        least = distance;
                        tile = at;
                        if (at.IsAt(middle))
                            break;
                    }
                }
        } else {
            isHere = false;
            tile = mUnknowne4.mTile;
            mBounds.SetBottom(tile.GetY());
            mBounds.SetLeft(tile.GetX());
            mBounds.SetTop(tile.GetY());
            mBounds.SetRight(tile.GetX());
        }
        mUnknown178 = tile;
    } else if (mUnknown178.GetX() == 0 && mUnknown178.GetY() == 0) {
        isHere = false;
        tile = mUnknowne4.mTile;
        mBounds.SetBottom(tile.GetY());
        mBounds.SetLeft(tile.GetX());
        mBounds.SetTop(tile.GetY());
        mBounds.SetRight(tile.GetX());
        mUnknown178 = tile;
    } else {
        tile = mUnknown178;
        isHere = true;
    }
    return isHere;
}

// (our name) the ones that are likelier to break come first
struct SubGroupUnitFirst {
    bool operator()(EECPAttackSubGroupUnit *a, EECPAttackSubGroupUnit *b) { return a->mUnknown7c > b->mUnknown7c; }
};

void EECPAttackSubGroup::FUN_0045aa2f()
{
    U32 i;

    SPEND(9, mUnits.size());
    mUnknown1e1 = true;
    std::sort(mUnits.begin(), mUnits.end(), SubGroupUnitFirst());
    if (mUnits.size() > 0) {
        mUnknown1e1 = false;

        U32 count = (U32)(KEPT)URoundUpS32(mUnits.size() * 0.25f);

        if (count < mUnits.size())
            for (i = 0; i < count; i++)
                mUnits[i]->mUnknown80 = true;
        for (S32 j = mUnits.size() - 1; j >= 0 && !mUnknown1e1; j--)
            if (GetUnit(j) != NULL && GetUnit(j)->mUnit != NULL)
                mUnknown1e1 = DAT_008d200c[44][mUnits[j]->mUnit->mClass->mAmmoType] != 0.0f;
    }
    mStats.FUN_004504fd(mUnits);
}

EECPIntelligencePlayerFile *EECPAttackSubGroup::FUN_0044e55f() const
{
    EECPIntelligence *intelligence = mPlayer->mCombatManager->mIntelligence;

    return intelligence->FUN_0044471f(FUN_004447b7());
}

bool EECPAttackSubGroup::FUN_0044e57e() const
{
    return mSearch == NULL || !mSearch->mIsDone;
}

KEPT EECPAttackSubGroup::FUN_0045abc1(EECPAttackSubGroup *other)
{
    S32 count = 0;
    KEPT part = 0.0f;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->FUN_00463b77())
            count++;
    if (count > 0)
        part = (KEPT)count / mUnits.size();
    return part;
}

void EECPAttackSubGroup::FUN_0045ac36()
{
    EETechTree *tree = mPlayer->mTechTree;

    mUnknown1e0 = false;
    for (S32 i = mUnits.size() - 1; i >= 0 && !mUnknown1e0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (unit != NULL) {
            EEUnitClass *unitClass = unit->mClass;

            if (unitClass->mBuildTechCount > 0)
                for (S32 j = unitClass->mBuildTechCount - 1; j >= 0 && !mUnknown1e0; j--) {
                    EETechTreeNode *node = tree->FUN_004019a1(unitClass->mBuildTechs[j]);

                    mUnknown1e0 = node != NULL && node->mData->mKind == kEventArea;
                }
            if (!mUnknown1e0)
                mUnknown1e0 = unit->mUpgrade->mAreaEffect > 1.0f;
        }
    }
}

void EECPAttackSubGroup::FUN_0045ad2f()
{
    mPassable.SetAll();
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        unit->mClass->FUN_0061e60c(unit, mPassable);
        mPassable.FUN_0044e4ba(mPassable);
    }
    mPassable.mUnknown0 = mPlayer->mPlayerNumber;
}

bool EECPAttackSubGroup::FUN_0045ad9b()
{
    U2DPoint<S32> tile;
    GE2DPoint place(0.0f, 0.0f);
    bool isDone = true;

    if (mUnits.size() > 0) {
        FUN_0045a524(tile, true, false);
        place.SetX((KEPT)tile.GetX());
        place.SetY((KEPT)tile.GetY());
        if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac((S32)place.GetX(), (S32)place.GetY()) == NULL
            || (place.GetX() == 0.0f && place.GetY() == 0.0f)) {
            if (mUnits.front()->mUnit->mUnknown1d8 == NULL) {
                place.SetX(mUnits.front()->mUnit->mTileX);
                place.SetY(mUnits.front()->mUnit->mTileY);
            } else if (mUnits.front()->mUnit->mUnknown1d8->mTileX != kOffTheMap) {
                place.SetX(mUnits.front()->mUnit->mUnknown1d8->mTileX);
                place.SetY(mUnits.front()->GetUnit()->mUnknown1d8->mTileY);
            }
        }
        mUnknowne4.mTile.X() = (S32)place.GetX();
        mUnknowne4.mTile.Y() = (S32)place.GetY();

        if (mUnits.size() > 0) {
            place.SetX(place.GetX() + 0.5f);
            place.SetY(place.GetY() + 0.5f);
            for (S32 i = mUnits.size() - 1; i >= 0; i--)
                if (!At(mUnits, i)->FUN_004447a1()) {
                    EEUnitGoal *goal = new EEUGLocation(place, true, true, false, 0.0f, false, 0);

                    if (!FUN_0045cbea(mUnits[i]->GetUnit(), goal, 0, kStatePrepareToMove))
                        delete goal;
                }
        }
    } else
        isDone = false;
    return isDone;
}

KEPT EECPAttackSubGroup::FUN_0045af8c()
{
    KEPT part = gPhysicsThread->GetRandomPart();

    if (part <= 0.42f)
        part = (KEPT)gPhysicsThread->FUN_005531c2(8, 11);
    else if (part >= 0.75f)
        part = (KEPT)gPhysicsThread->FUN_005531c2(1, 3);
    else
        part = (KEPT)gPhysicsThread->FUN_005531c2(1, 10);
    SetCaution(part * 0.1f);
    if (GetCaution() < 0.0f)
        mCaution = 0.01f;
    if (GetCaution() > 1.0f)
        mCaution = 1.0f;
    return GetCaution();
}

void EECPAttackSubGroup::FUN_0045b045(const U2DPoint<S32> &from, const U2DPoint<S32> &to, float *costs)
{
    for (S32 i = 0; i < kWayCosts; i++)
        costs[i] = 0.0f;
    costs[kWayCostCaution] = GetCaution();
}

KEPT EECPAttackSubGroup::FUN_0045b064()
{
    SPEND(11, mUnits.size());
    EEUnitSet *antiAir = DAT_00917570.FUN_0040dd73(kSetAntiAir);
    KEPT part = 1.0f;
    float count = 0.0f;

    if (mUnits.size() > 0) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i]->mUnit;

            if ((unit->mClass->mTerrain & kUnitInAir) || antiAir->FUN_0052bfa4(unit->mClass->mIndex))
                count += 1.0f;
        }
        part = (mUnits.size() - count) / mUnits.size();
        if (!mTask.mUnknown30 || (mTask.mUnknown2c != 3 && mTask.mUnknown28 != 10)) {
            if (count != 0.0f) {
                part -= kTowersPerUnit * count;
                if (kLeastPart > part)
                    part = kLeastPart;
            } else if (gPhysicsThread->GetRandomPart() >= kTowersRandomPart)
                part = gPhysicsThread->FUN_005531a8(kTowersLeast, kTowersMost);
            else
                part = (float)part;
        }
    }
    return part;
}

S32 EECPAttackSubGroup::FUN_0045b1c9()
{
    return mTargets.size();
}

U2DPoint<S32> EECPAttackSubGroup::FUN_0045b1dc(bool isAnyAlly)
{
    return mUnknowne4.mTile;
}

S32 EECPAttackSubGroup::FUN_0045b1f7()
{
    S32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1())
            count++;
    return count;
}

bool EECPAttackSubGroup::FUN_0045b231(EECPAttackSubGroup *other, std::vector<EEComplexUnit *> &units)
{
    EECPILocation place;
    EECPAttackSubGroupUnit *made;

    other->mBounds = mBounds;
    other->mUnknowncc = mUnknowncc;
    other->mTask = mTask;
    other->mUnknowne4 = mUnknowne4;
    other->mGroup = mGroup;
    other->mUnknown190 = mUnknown190;
    other->mUnknown188 = NULL;
    other->mNextGuard = 0;
    other->mNextGo = 0;
    other->mNextFollow = 0;
    other->mNextTargets = 0;
    other->mNextUpdate = 0;
    other->mUnknown1ac = 0;
    other->mNextPlace = 0;
    other->mGatherUntil = mGatherUntil;
    other->mReach = mReach;
    other->mUnknown1b0 = mUnknown1b0;
    other->mState = 0;
    other->mRole = mRole;
    other->mSplit = mSplit;
    other->mKind = mKind;
    other->mUnknown1dc = mUnknown1dc;
    other->mUnknown1dd = mUnknown1dd;
    other->mUnknown1de = mUnknown1de;
    other->mUnknown1df = mUnknown1df;
    other->mUnknown1e0 = mUnknown1e0;
    other->mCaution = mCaution;
    other->mUnknown178 = mUnknown178;
    if (units.size() > 0 && mSplit != kSplitByArea)
        mSplitCount++;
    other->mSplitCount = mSplitCount;
    for (S32 i = units.size() - 1; i >= 0; i--) {
        made = FUN_00455331(units[i], other, false);
        made->Slot48();
        if (other->mUnknown1df)
            made->mUnknown82 = true;
        other->mUnits.push_back(made);
    }
    other->FUN_0045aa2f();

    bool isDone = units.size() > 0;

    FUN_0045d927(units);
    if (mUnits.size() > 0)
        FUN_0045d7bb();
    if (other->mUnits.size() > 0)
        other->FUN_0045d7bb();
    mSplit = 0;
    other->mSplit = 0;
    return isDone;
}

EECPASTargetUnit *EECPASTargetUnit::FUN_0045b4a7(EEComplexUnit *unit)
{
    EECPASTargetUnit *target = DAT_008cf5b0.New();

    target->FUN_0046134c(unit);
    target->mUnknown10 = 0;
    target->mUnknownc = 0;
    return target;
}

void EECPASTargetUnit::FUN_0045b4cb(EECPASTargetUnit *target)
{
    target->FUN_00461333();
    DAT_008cf5b0.Delete(target);
}

void EECPASTargetUnit::FUN_0045b4e3()
{
    DAT_008cf5b0.DumpStats(false);
    DAT_008cf5b0.Clear();
}

void EECPAttackSubGroup::FUN_0045b4fb()
{
    std::vector<EEComplexUnit *> units;
    EECPPersonnel *personnel = mGroup->mCommander->mPersonnel;

    if (mUnknown188 != NULL) {
        mUnknown188->FUN_0048199a();
        mUnknown188->FUN_00481857();
        mUnknown188->Dereference();
        mUnknown188 = NULL;
    }
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        FUN_0045a012(mUnits[i]);
        mUnits[i]->GetUnit()->Reference();
        units.push_back(mUnits[i]->GetUnit());
        mUnits[i]->FUN_00406d8f();
        mUnits[i]->Dereference();
    }
    mUnits.clear();
    for (S32 j = units.size() - 1; j >= 0; j--) {
        if (mGroup->mContinent != 0 && !units[j]->mClass->FUN_00404b37()) {
            mPlayer->mCombatManager->mAttackCommander->FUN_00450e07(units[j]);
            SPEND(4, units[j]);
        } else
            personnel->FUN_00483a4d(units[j]);
        units[j]->FUN_004fcad3();
    }
}

KEPT EECPAttackSubGroup::FUN_0045b752(EECPAttackSubGroup *other)
{
    float distance = 0.0f;
    U2DPoint<S32> there;
    U2DPoint<S32> here;

    if (other != NULL && other != this) {
        other->FUN_0045a524(there, true, false);
        FUN_0045a524(here, true, false);
        if (there.GetX() != here.GetX() || there.GetY() != here.GetY())
            distance = here.FUN_004120d7(there);
    }
    return distance;
}

KEPT EECPAttackSubGroup::FUN_0045b7bc(EECPAttackSubGroup *other)
{
    float distance = 0.0f;
    U2DPoint<S32> there;
    U2DPoint<S32> here;

    if (other != NULL && other != this) {
        other->FUN_0045a524(there, true, false);
        FUN_0045a524(here, true, false);
        if (there.GetX() != here.GetX() || there.GetY() != here.GetY())
            distance = here.FUN_0041210d(there);
    }
    return distance;
}

S32 EECPAttackSubGroup::FUN_0045b826(SubGroupUnitsByArea &units, bool onlyOutside)
{
    if (mUnits.size() > 1)
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (GetUnit(i)->mUnit->mUnknown1d8 == NULL || !onlyOutside) {
                U16 continent = DAT_00917bc8.FUN_0041e111(
                    GetUnit(i)->mUnit->mUnknown1d8 != NULL ? GetUnit(i)->GetUnit()->mUnknown1d8 : GetUnit(i)->mUnit);
                SubGroupUnitsByArea::iterator at = units.find(continent);

                if (at != units.end())
                    (*at).second->push_back(mUnits[i]);
                else {
                    std::vector<EECPAttackSubGroupUnit *> *there = new std::vector<EECPAttackSubGroupUnit *>;

                    there->push_back(GetUnit(i));
                    units.insert(std::make_pair(continent, there));
                }
            }
    return units.size();
}

S32 EECPAttackSubGroup::FUN_0045b9bd(SubGroupUnitsByArea &units, bool onlyOutside)
{
    if (mUnits.size() > 1)
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (mUnits[i]->mUnit->mUnknown1d8 == NULL || !onlyOutside) {
                U16 area = mUnits[i]->GetUnit()->mUnknown1d8 != NULL ? GetUnit(i)->GetUnit()->mUnknown1d8->FUN_005ecb38()
                                                                 : GetUnit(i)->mUnit->FUN_005ecb38();
                SubGroupUnitsByArea::iterator at = units.find(area);

                if (at != units.end())
                    (*at).second->push_back(mUnits[i]);
                else {
                    std::vector<EECPAttackSubGroupUnit *> *there = new std::vector<EECPAttackSubGroupUnit *>;

                    there->push_back(mUnits[i]);
                    units.insert(std::make_pair(area, there));
                }
            }
    return units.size();
}

void EECPAttackSubGroup::FUN_0045bb4c(bool isStateToo)
{
    EECPAGOrder order;

    order.mKind = kOrderSplit;
    order.FUN_00441f22(this);
    order.mIsSet = true;
    mGroup->mOrders.push_back(order);
    if (isStateToo) {
        order.mState = kGroupIdle;
        order.mKind = kOrderState;
        order.mIsSet = true;
        mGroup->mOrders.push_back(order);
    }
}

bool EECPAttackSubGroup::FUN_0045bbb7(bool isAlways)
{
    EECPILocation here;

    FUN_0044e7cb(here);
    if (isAlways || here.mTile.DistanceToSquared(mTask.mLocation.mTile) > 100)
        FUN_0045d53b(mTask.mLocation);
    return true;
}

EEAutoPathRequest *EECPAttackSubGroup::FUN_0045bc05(const U2DPoint<S32> &from, const U2DPoint<S32> &to, S32 limit,
                                      EEAIGraphPathGoalModifierBase *modifier)
{
    EEAutoPathRequest *request = DAT_00917d00.FUN_004a15e7(mPlayer->GetPlayerNumber(), from, to, mPassable, 1, limit, modifier, true);
    mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    return request;
}

bool EECPAttackSubGroup::FUN_0045bc50(EEComplexUnit *unit)
{
    bool isSo = false;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mUnit == unit) {
            isSo = true;
            break;
        }
    return isSo;
}

S32 EECPAttackSubGroup::FUN_0045bc8c(EEComplexUnit *unit, std::vector<EECPAttackSubGroup *> &groups)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mUnit == unit)
            groups.push_back(this);
    return groups.size();
}

void EECPAttackSubGroup::FUN_0045bcea(EECPILocation &place)
{
    U2DPoint<S32> here;

    here = FUN_0045c904();

    float facing = FUN_0062d563(here, place.mTile);

    mFormation->FUN_0045206d();
    mFormation->mUnknown18 = false;
    mFormation->FUN_00452c88(place, facing);
}

bool EECPAttackSubGroup::FUN_0045bd56()
{
    EECPIntelligencePlayerFile *file = mGroup->mCommander->GetFile(mGroup->mTask.mPlayer);
    float reach = mReach;
    bool isDone;

    SPEND(15, mUnits.size());
    while (!mUnknown188->FUN_00444767()) {
        EEComplexUnit *unit = mUnknown188->FUN_00444760();

        mUnknown188->FUN_00482028();
        if (unit != NULL) {
            KEPT sight = file->FUN_0047d0d9(unit->mUpgrade->mLineOfSight);

            if (sight > reach)
                reach = sight;

            EECPAttackSubGroupUnit *made = FUN_00455331(unit, this, false);

            made->Slot48();
            mUnits.push_back(made);
        }
    }
    FUN_0045aa2f();
    isDone = FUN_0045ad9b();
    mGroup->mCommander->mPersonnel->FUN_00482908(mUnknown188->mNumber);
    mUnknown188->Dereference();
    mUnknown188 = NULL;
    FUN_0045d7bb();
    return isDone;
}

void EECPAttackSubGroup::FUN_0045be53(bool isAll)
{
    U2DRectangle<S32> area;
    U2DPoint<S32> tile;
    S32 reach = mReach;
    U32 count = 0;

    FUN_0045a238();
    if (FUN_0045a524(tile, true, false)) {
        area = mBounds;
        area.FUN_0041da0d(reach < kMostReach ? reach : kMostReach, true);
        Slot158(area, isAll);
        if (mUnknown1e0)
            FUN_0045eae7();
        FUN_00459a68();
        count = mTargets.size() + mLesserTargets.size();
    }
    if (mState == kGroupFights)
        mNextTargets = gPhysicsThread->mTime + EEWorld::DAT_00918300.mPlayerCount * 500;
    else if (mState == kGroupState2002)
        mNextTargets = gPhysicsThread->mTime;
    else
        mNextTargets = gPhysicsThread->mTime + EEWorld::DAT_00918300.mPlayerCount * 1500;
    if (count >= 30) {
        if (count < 40)
            mNextTargets += 5000;
        else if (count >= 80 && mTargets.size() >= 5)
            mNextTargets += 19000;
        else
            mNextTargets += 8000;
    }
    if (mTargets.size() > 0)
        FUN_0045d45c();
}

// (our name) those whose mUnknown64 is greatest come first
struct SubGroupUnitByUnknown64 {
    bool operator()(EECPAttackSubGroupUnit *a, EECPAttackSubGroupUnit *b) { return a->GetUnknown64() > b->GetUnknown64(); }
};

#ifdef PORT
#define PART_OF_TEN(tenths) (tenths) / 10.0f
#else
#define PART_OF_TEN(tenths) (tenths) / 10
#endif

void EECPAttackSubGroup::FUN_0045bfc9(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEGroupPart *> parts;
    SubGroupUnitsByArea areas;
    SubGroupUnitsByArea::iterator at;
    std::vector<EECPAttackSubGroupUnit *> sorted;
    std::vector<EEComplexUnit *> all;
    std::vector<EECPAttackSubGroupUnit *> some;
    S32 half = GetUnitCount() / 2U;
    bool areFastest = gPhysicsThread->FUN_005531c2(0, 2) != 0;
    S32 i;

    if ((U32)GetUnitCount() > 1) {
        if (mSplit == kSplitBySpeed) {
            float part;

            // a whole number: it's always 0
            if (gPhysicsThread->GetRandomPart() < 0.65f) {
                part = PART_OF_TEN(gPhysicsThread->FUN_005531c2(3, 7));
                if ((U32)GetUnitCount() * part <= 0.0f)
                    part = 0.5f;
            } else
                part = PART_OF_TEN(gPhysicsThread->FUN_005531c2(3, 7));
            FUN_0045ca47(some, areFastest, part);
            if (some.size() >= (U32)GetUnitCount() && !some.empty())
                some.pop_back();
            for (std::vector<EECPAttackSubGroupUnit *>::iterator it = some.begin(); it != some.end(); ++it)
                if (*it != NULL && (*it)->mUnit != NULL && (*it)->mUnit->mUnknown1d8 == NULL)
                    units.push_back((*it)->GetUnit());
        } else if (mSplit == kSplitByUnknown64) {
            sorted = mUnits;
            std::sort(sorted.begin(), sorted.end(), SubGroupUnitByUnknown64());
            if ((S32)sorted.size() < half)
                half = sorted.size();
            for (i = 0; i < half && sorted[i]->mUnknown64 >= 0.7f; i++)
                units.push_back(sorted[i]->GetUnit());
        } else if (mSplit == kSplitByArea) {
            FUN_0045b826(areas, true);
            if (areas.size() > 1)
                for (i = (*areas.begin()).second->size() - 1; i >= 0; i--)
                    units.push_back((*(*areas.begin()).second)[i]->GetUnit());
            for (at = areas.begin(); at != areas.end(); ++at)
                delete (*at).second;
            areas.clear();
        } else if (mSplit == kSplitByDistance) {
            all.reserve(mUnits.size());
            for (i = mUnits.size() - 1; i >= 0; i--)
                all.push_back(mUnits[i]->GetUnit());
            EEGroup::FUN_005f70a3(all, parts, 0, false);
            if (parts.size() > 1) {
                S32 which = gPhysicsThread->FUN_004605b6(parts);

                units.insert(units.end(), parts[which]->mUnits.begin(), parts[which]->mUnits.end());
            }
            DeleteAll(parts);
        } else if ((S32)(FUN_00409870() - half) > 0)
            for (i = half - 1; i >= 0; i--) {
                EEComplexUnit *unit = FUN_00409883(i);

                if (unit != NULL && unit->mUnknown1d8 == NULL)
                    units.push_back(unit);
            }
    }
}

EECPAttackSubGroupUnit *EECPAttackSubGroup::FUN_0045c44b(EEComplexUnit *unit)
{
    EECPAttackSubGroupUnit *found = NULL;

    for (S32 i = mUnits.size() - 1; i >= 0 && found == NULL; i--)
        if (At(mUnits, i)->GetUnit() == unit)
            found = At(mUnits, i);
    return found;
}

bool EECPAttackSubGroup::FUN_0045c48b()
{
    EEPlayer *player = (EEPlayer *)EEWorld::DAT_00918300.mPlayers[mTask.GetPlayerNumber()];
    bool isSo = false;

    if (player != NULL && player->mUnknown466) {
        isSo = true;
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            if (FUN_00631b64(mUnits[i]->GetUnit(), player, true)) {
                isSo = false;
                break;
            }
    }
    return isSo;
}

void EECPAttackSubGroup::FUN_0045c4fe(U2DPoint<S32> &tile, std::vector<EECPAttackSubGroupUnit *> &units)
{
    std::vector<EEComplexUnit *> all;
    GE2DPoint middle(0.0f, 0.0f);
    GERectangle bounds;

    if (units.size() != 0) {
        all.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--)
            all.push_back(units[i]->GetUnit());
        FUN_0062c8a6(all, bounds, 0);
        bounds.GetCenter(middle);
        tile.SetXY((S32)middle.GetX(), (S32)middle.GetY());
    } else
        tile.SetXY(0, 0);
}

U16 EECPAttackSubGroup::FUN_0045c5f0()
{
    std::map<U16, S32> counts;
    S32 i;
    std::map<U16, S32>::iterator at;
    U16 most = 0;

    SPEND(1, mUnits.size());
    for (i = mUnits.size() - 1; i >= 0; i--) {
        U16 continent = DAT_00917bc8.FUN_004262b5(GetOutermost(mUnits[i]->mUnit));

        if (continent != 0) {
            at = counts.find(continent);
            if (at != counts.end())
                (*at).second++;
            else
                counts.insert(std::make_pair(continent, (S32)1));
        }
    }
    if (counts.size() > 0) {
        at = counts.begin();

        std::pair<U16, S32> theBest = *at;
        std::pair<U16, S32> best = theBest;

        for (++at; at != counts.end(); ++at)
            if ((*at).second > best.second)
                best = *at;
        most = best.first;
    }
    return most;
}

void EECPAttackSubGroup::FUN_0045c702(std::vector<EEComplexUnit *> &units)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1() && mUnits[i]->mUnit->mHitPoints > 0)
            units.push_back(At(mUnits, i)->GetUnit());
}

bool EECPAttackSubGroup::FUN_0045c762()
{
    U32 count = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (unit->GetWaypointCount() < (unit->FUN_0046123f() > kFast ? 3 : 7) || unit->GetState() == kStateIdle
            || (unit->GetState() >= kStateWaitForObstacleToClear && unit->GetState() <= kStatePostCollisionNextWaypoint))
            count++;
    }
    bool isSo = count == mUnits.size();

    return isSo;
}

bool EECPAttackSubGroup::FUN_0045c815()
{
    bool hasNone = !FUN_0045b1c9();

    return hasNone;
}

bool EECPAttackSubGroup::FUN_0045c821(const EECPILocation &place)
{
    EEAIPathSubSector *there = place.FUN_0044f641();
    U2DPoint<S32> tile;
    bool isThere = FUN_0045a524(tile, true, false);

    if (isThere && tile.GetX() != kOffTheMap) {
        EEAIPathSubSector *here = DAT_00917bc8.GetSubSectorAt(tile);

        if (here != NULL) {
            isThere = here == there || tile.DistanceToSquared(place.mTile) <= 64;
            if (!isThere && here->FUN_0041e7c3(there))
                isThere = FUN_0045c762();
        }
    }
    return isThere;
}

bool EECPAttackSubGroup::FUN_0045c8ba(const EECPILocation &place)
{
    return true;
}

bool EECPAttackSubGroup::FUN_0045c8c8(EEComplexUnit *unit)
{
    bool isSo = false;

    for (U32 i = 0; i < mUnits.size(); i++)
        if (mUnits[i]->mUnit == unit) {
            isSo = mUnits[i]->mUnknown80;
            break;
        }
    return isSo;
}

U2DPoint<S32> EECPAttackSubGroup::FUN_0045c904()
{
    U2DPoint<S32> tile;

    FUN_0045a524(tile, true, false);
    return tile;
}

S32 EECPAttackSubGroup::FUN_0045c92f()
{
    S32 sum = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        sum += mUnits[i]->mUnit->mClass->mField_1ac;
    return sum;
}

KEPT EECPAttackSubGroup::FUN_0045c967()
{
    U2DPoint<S32> here;
    float part = 0.0f;
    S32 whole = mUnknowne4.mTile.DistanceToSquared(mTask.mLocation.mTile);

    here = FUN_0045c904();

    S32 left = here.DistanceToSquared(mTask.mLocation.mTile);

    if (whole > 0)
        part = (KEPT)left / whole;
    return part;
}

bool EECPAttackSubGroup::FUN_0045c9ce()
{
    U2DPoint<S32> middle;
    bool isSo = false;

    if (mTask.mUnknown30) {
        if (mTask.mTarget == NULL)
            isSo = mTask.mUnknown2c == 2 && mNextGuard < gPhysicsThread->mTime;
        else {
            FUN_0045c4fe(middle, mUnits);
            isSo = mTask.mTarget->FUN_004446ae(middle.GetX(), middle.GetY()) > 100.0f;
        }
    }
    return isSo;
}

void EECPAttackSubGroup::FUN_0045ca47(std::vector<EECPAttackSubGroupUnit *> &units, bool areFastest, float part)
{
    std::multimap<float, EECPAttackSubGroupUnit *> bySpeed;
    std::multimap<float, EECPAttackSubGroupUnit *>::iterator at;
    std::multimap<float, EECPAttackSubGroupUnit *>::reverse_iterator back;
    S32 i;

    if (part > 0.0f && mUnits.size() > 0) {
        for (i = mUnits.size() - 1; i >= 0; i--)
            if (mUnits[i]->mUnit != NULL) {
                bySpeed.insert(std::make_pair(mUnits[i]->mUnit->mUpgrade->GetSpeed(), mUnits[i]));
            }

        S32 count = (S32)(mUnits.size() * part);

        if (areFastest) {
            back = bySpeed.rbegin();
            for (i = 0; back != bySpeed.rend() && i < count; i++) {
                units.push_back((*back).second);
                ++back;
            }
        } else {
            at = bySpeed.begin();
            for (i = 0; at != bySpeed.end() && i < count; i++) {
                units.push_back((*at).second);
                ++at;
            }
        }
    }
}

bool EECPAttackSubGroup::FUN_0045cbea(EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state)
{
    bool isDone = false;

    if (unit != NULL && unit->mHitPoints > 0 && unit->mTileX != kOffTheMap && !unit->mUnknown33b) {
        mGroup->mCommander->mUpdated++;
        unit->FUN_005f05bd(goal, isBefore, 0);
        unit->EnterState(state);
        isDone = true;
    }
    return isDone;
}

void EECPAttackSubGroup::FUN_0045cc43(U32 state)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i]->mUnit;

        if (unit != NULL)
            unit->SetUnknown324(state);
    }
}

void EECPAttackSubGroup::FUN_0045cc81()
{
    EECPAGOrder order;

    order.FUN_00441f22(this);
    order.mKind = kOrderRemove;
    order.mIsSet = true;
    mGroup->mOrders.push_back(order);
}

bool EECPAttackSubGroup::FUN_0045ccc3()
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEGroupPart *> parts;
    SubGroupUnitsByArea areas;
    SubGroupUnitsByArea::iterator at;
    bool isSplit = false;
    S32 split = kSplitNot;
    EECPAGOrder order;

    SPEND(13, mUnits.size());
    if (mSplitCount == 0 && mUnits.size() > 2 && mSplit != kSplitNever && mGroup->mContinent == 0) {
        units.reserve(mUnits.size());
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            units.push_back(mUnits[i]->GetUnit());
        EEGroup::FUN_005f70a3(units, parts, 0, false);
        if (!parts.empty()) {
            float chance = 0.35f;

            if (mPlayer->mDifficulty != 0)
                chance = 0.65f;
            if (gPhysicsThread->GetRandomPart() <= chance) {
                split = kSplitByDistance;
                isSplit = true;
            }
        } else {
            float chance = 0.1f;

            if (mPlayer->mDifficulty != 0)
                chance = 0.35f;
            if (gPhysicsThread->GetRandomPart() <= chance) {
                isSplit = true;
                FUN_0045b826(areas, true);
                if (areas.size() > 1)
                    split = kSplitByArea;
                else if (gPhysicsThread->mRandom.Generate() <= 0.25f)
                    split = kSplitByUnknown64;
                else
                    split = gPhysicsThread->mRandom.Generate() <= 0.15f ? kSplitBySpeed : kSplitHalf;
                for (at = areas.begin(); at != areas.end(); ++at)
                    delete (*at).second;
                areas.clear();
            }
        }
        DeleteAll(parts);
        if (isSplit) {
            order.mKind = kOrderSplit;
            mSplit = split;
            order.mUnknown30 = split;
            order.FUN_00441f22(this);
            order.mIsSet = true;
            mGroup->mOrders.push_back(order);
            order.mUnknown30 = 0;
            order.mState = kGroupIdle;
            order.mKind = kOrderState;
            order.mIsSet = true;
            mGroup->mOrders.push_back(order);
        }
    }
    return isSplit;
}

EECPAttackSubGroupUnit *EECPAttackSubGroup::FUN_0045cf87(EEComplexUnit *unit)
{
    EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(unit->GetUnknown1ec());
    EECPAttackSubGroupUnit *found = NULL;

    if (goal != NULL)
        for (S32 i = FUN_00409870() - 1; i >= 0; i--)
            if (goal->GetTargetUnit() == FUN_00409883(i)) {
                found = FUN_004098ac(i);
                break;
            }
    return found;
}

S32 EECPAttackSubGroup::FUN_0045cfea(U32 major, U32 minor, FSFile &file)
{
    S32 kind = 0;
    S32 number = 0;
    U32 count = 0;
    U32 i;
    S32 result = file.Read(count);

    if (result == 0) {
        mUnits.resize(count, NULL);
        for (i = 0; i < count; i++) {
            result = file.Read(kind);
            if (result == 0) {
                EECPAttackSubGroupUnit *&unit = GetUnit(i);

                unit = FUN_00455442(NULL, this, kind);
                GetUnit(i)->FUN_00463d6d(major, minor, file);
            }
        }
    }
    count = 0;
    result = file.Read(count);
    if (result == 0) {
        mWay.resize(count);
        for (i = 0; i < count; i++)
            if (result == 0) {
                result = mWay[i].mTile.Load(file);
                if (result == 0)
                    result = file.Read(mWay[i].mKind);
            }
    }
    if (result == 0)
        result = mBounds.Load(file);
    if (result == 0)
        result = mUnknowncc.FUN_0047c5f9(major, minor, file);
    if (result == 0)
        result = mUnknowne4.FUN_0047c5f9(major, minor, file);
    if (result == 0)
        result = mTask.FUN_0044203e(major, minor, file);
    if (result == 0) {
        number = 0;
        result = file.Read(number);
        mUnknown188 = (EECPPersonnelRequest *)number;
    }
    if (result == 0)
        result = file.Read(mReach);
    if (result == 0)
        result = file.Read(mCaution);
    if (result == 0)
        result = file.Read(mNumber);
    if (result == 0)
        result = file.Read(mNextTargets);
    if (result == 0)
        result = file.Read(mNextUpdate);
    if (result == 0)
        result = file.Read(mUnknown1ac);
    if (result == 0)
        result = file.Read(mUnknown1b0);
    if (result == 0)
        result = file.Read(mNextFollow);
    if (result == 0)
        result = file.Read(mNextGo);
    if (result == 0)
        result = file.Read(mNextGuard);
    if (result == 0)
        result = file.Read(mSplitCount);
    if (result == 0)
        result = file.Read(mState);
    if (result == 0)
        result = file.Read(mKind);
    if (result == 0)
        result = file.Read(mUnknown1dc);
    if (result == 0)
        result = file.Read(mUnknown1dd);
    if (result == 0)
        result = file.Read(mUnknown1de);
    if (result == 0)
        result = file.Read(mUnknown1df);
    if (result == 0)
        result = file.Read(mRole);
    if (result == 0)
        result = file.Read(mSplit);
    return result;
}

void EECPAttackSubGroup::FUN_0045d347()
{
    EECPILocation place;
    GE3DPoint point(0.0f, 0.0f, 0.0f);
    S32 nearX;
    S32 nearY;

    if (mUnknowncc.mTile.GetX() == 0 && mUnknowncc.mTile.GetY() == 0)
        mUnknowncc = mTask.mLocation;
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mUnknowncc.mTile) == NULL)
    {
        mUnknowncc.mTile.SetX(mUnknowne4.mTile.GetX());
        mUnknowncc.mTile.SetY(mUnknowne4.mTile.GetY());
    }

    S32 x = mUnknowncc.mTile.GetX();
    S32 y = mUnknowncc.mTile.GetY();

    point.SetX((KEPT)x);
    point.SetY((KEPT)y);
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y) == NULL) {
        EEWorld::DAT_00918300.GetMap()->GetClosestTile(point, nearX, nearY);
        if (EEWorld::DAT_00918300.GetMap()->GetTile(nearX, nearY) != NULL) {
            point.SetX((KEPT)nearX);
            point.SetY((KEPT)nearY);
        }
    }
    place.mTile.SetXY((S32)point.GetX(), (S32)point.GetY());
    FUN_0045bcea(place);
}

bool EECPAttackSubGroup::FUN_0045d45c()
{
    bool isAny = false;

    SPEND(1, mUnits.size());
    for (S32 i = mTargets.size() - 1; i >= 0; i--) {
        EECPASTargetUnit *target = GetTarget(i);

        GetTarget(i);
        target->mUnknown10 = 0;
        for (S32 j = mUnits.size() - 1; j >= 0; j--)
            if (mUnits[j]->FUN_00463b0d(target)) {
                target->mUnknown10++;
                isAny = true;
                break;
            }
        if (target->mUnknown10 == 0) {
            mTargets.erase(mTargets.begin() + i);
            EECPASTargetUnit::FUN_0045b4cb(target);
        }
    }
    return isAny;
}

void EECPAttackSubGroup::FUN_0045d53b(const EECPILocation &place)
{
    mUnknowncc = place;
    FUN_0045d347();
}

void EECPAttackSubGroup::FUN_0045d55b(EECPAttackSubGroupUnit *unit, const EECPILocation &place, bool isForced)
{
    GE2DPoint point(0.0f, 0.0f);
    EECPILocation there(place);

    if (!there.FUN_0044e547() && !there.IsOnMap())
        there.FUN_0047c879();
    if (unit != NULL && there.IsOnMap()) {
        point.SetX((KEPT)there.mTile.GetX());
        point.SetY((KEPT)there.mTile.GetY());

        EEUGLocation *goal = new EEUGLocation(point, true, isForced, false, 0.0f, false, 0);

        if (!FUN_0045cbea(unit->GetUnit(), goal, isForced, kStatePrepareToMove))
            delete goal;
    }
}

void EECPAttackSubGroup::FUN_0045d624()
{
    EECPILocation place;

    if (mTask.mLocation.mArea != 0) {
        place = mTask.mLocation;
        place.FUN_0047c6cc();
        mTask.mLocation = place;
    }
}

void EECPAttackSubGroup::FUN_0045d663()
{
    std::vector<WayPart> way;
    WayPart part;
    S32 i = 0;

    // not back to the middle of the subsector that it's in
    if (mSearch->mWay.size() > 2) {
        EEAIPathSubSector *first = DAT_00917bc8.GetSubSectorAt(*mSearch->mWay.begin());
        U16 continent = first->mContinent;

        if (continent == FUN_0045c5f0() && first->mKind != 13)
            i = 1;
    }
    for (; i < (S32)mSearch->mWay.size(); i++) {
        EEAIPathSubSector *there = DAT_00917bc8.GetSubSectorAt(mSearch->mWay[i]);

        part.mTile = there->mCenter;
        part.mKind = there->mKind;
        way.push_back(part);
    }
    FUN_0045e0ff(way);
    Slot184();
    if (mWay.size() > 0)
        mUnknowncc.mTile = mWay.front().mTile;
    else
        mUnknowncc = mTask.mLocation;
    FUN_0045a2a7();
}

void EECPAttackSubGroup::FUN_0045d7bb()
{
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mUnknowne4.mTile) == NULL && !EEWorld::DAT_00918300.mUnknownb98)
        FUN_0045ad9b();
    FUN_0045aa2f();
    FUN_0045ac36();
    FUN_0045ad2f();
    Slot198();
    FUN_0045e148();
}

bool EECPAttackSubGroup::FUN_0045d814(U32 unit)
{
    bool isDone = false;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (GetUnit(i)->mUnit->mUnitID == unit) {
            EECPAttackSubGroupUnit *one = GetUnit(i);

            one->mUnit->SetUnknown324(kUnitNoGroupState);
            one->mUnit->SetUnknown328(0);
            one->mUnit->SetUnknown32c(0);
            FUN_0045a012(one);
            one->FUN_00406d8f();
            mUnits.erase(mUnits.begin() + i);
            one->Dereference();
            isDone = true;
            if (mUnits.size() > 0)
                FUN_0045d7bb();
            break;
        }
    return isDone;
}

void EECPAttackSubGroup::FUN_0045d927(std::vector<EEComplexUnit *> &units)
{
    bool isAny = false;

    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = units[i];

        for (std::vector<EECPAttackSubGroupUnit *>::iterator at = mUnits.begin(); at != mUnits.end(); ++at)
            if ((*at)->mUnit == unit) {
                EECPAttackSubGroupUnit *one = *at;

                one->mUnit->SetUnknown324(kUnitNoGroupState);
                one->mUnit->SetUnknown328(0);
                one->mUnit->SetUnknown32c(0);
                FUN_0045a012(one);
                mUnits.erase(at);
                one->Dereference();
                isAny = true;
                break;
            }
    }
    if (isAny && mUnits.size() > 0)
        FUN_0045d7bb();
}

S32 EECPAttackSubGroup::FUN_0045da13(U32 major, U32 minor)
{
    S32 result = 0;
    U32 i = 0;

    while (i < mUnits.size()) {
        result = mUnits[i]->FUN_00463fae(major, minor);
        if (result == 0) {
            if (mUnits[i]->mUnit != NULL && EECPCombatManager::FUN_004720bd(GetUnit(i)->GetUnit())) {
                mUnits[i]->GetUnit()->SetUnknown324(mState);
                mUnits[i]->Slot48();
                i++;
            } else {
                mUnits[i]->Dereference();
                mUnits.erase(mUnits.begin() + i);
            }
        }
    }
    if (result == 0) {
        result = mUnknowncc.FUN_0047c676(major, minor);
        if (result == 0) {
            result = mUnknowne4.FUN_0047c676(major, minor);
            if (result == 0)
                result = mTask.FUN_004420da(major, minor);
        }
    }
    mUnknown188 = (S32)mUnknown188 != -1 ? mGroup->mCommander->mPersonnel->FUN_004612ef((U32)mUnknown188) : NULL;
    if (mUnknown188 != NULL)
        mUnknown188->Reference();
    if (mUnits.size() > 0)
        FUN_0045d7bb();
    if (mGatherUntil == 0 && mState == kGroupGathers && gPhysicsThread != NULL)
        mGatherUntil = gPhysicsThread->mTime + 10000;
    return result;
}

void EECPAttackSubGroup::FUN_0045dc1c(U32 time)
{
    if (mTask.mUnknown30) {
        mNextGo = gPhysicsThread->FUN_005531c2(30000, 90000) + time;
        FUN_0045d53b(mTask.mLocation);
    }
}

S32 EECPAttackSubGroup::FUN_0045dc5c(U32 major, U32 minor, FSFile &file)
{
    S32 kind = 0;
    S32 number = 0;
    U32 count = mUnits.size();
    U32 i;
    S32 result = file.Write(count);

    if (result == 0)
        for (i = 0; i < count; i++)
            if (result == 0) {
                kind = mUnits[i]->mKind;
                result = file.Write(kind);
                if (result == 0)
                    result = mUnits[i]->FUN_00464088(major, minor, file);
            }
    count = mWay.size();
    result = file.Write(count);
    if (result == 0)
        for (i = 0; i < count; i++)
            if (result == 0) {
                result = mWay[i].mTile.Save(file);
                if (result == 0)
                    result = file.Write(mWay[i].mKind);
            }
    if (result == 0)
        result = mBounds.Save(file);
    if (result == 0)
        result = mUnknowncc.FUN_0047c680(major, minor, file);
    if (result == 0)
        result = mUnknowne4.FUN_0047c680(major, minor, file);
    if (result == 0)
        result = mTask.FUN_0044213e(major, minor, file);
    number = mUnknown188 != NULL ? mUnknown188->mNumber : -1;
    if (result == 0)
        result = file.Write(number);
    if (result == 0)
        result = file.Write(mReach);
    if (result == 0)
        result = file.Write(mCaution);
    if (result == 0)
        result = file.Write(mNumber);
    if (result == 0)
        result = file.Write(mNextTargets);
    if (result == 0)
        result = file.Write(mNextUpdate);
    if (result == 0)
        result = file.Write(mUnknown1ac);
    if (result == 0)
        result = file.Write(mUnknown1b0);
    if (result == 0)
        result = file.Write(mNextFollow);
    if (result == 0)
        result = file.Write(mNextGo);
    if (result == 0)
        result = file.Write(mNextGuard);
    if (result == 0)
        result = file.Write(mSplitCount);
    if (result == 0)
        result = file.Write(mState);
    if (result == 0)
        result = file.Write(mKind);
    if (result == 0)
        result = file.Write(mUnknown1dc);
    if (result == 0)
        result = file.Write(mUnknown1dd);
    if (result == 0)
        result = file.Write(mUnknown1de);
    if (result == 0)
        result = file.Write(mUnknown1df);
    if (result == 0)
        result = file.Write(mRole);
    if (result == 0)
        result = file.Write(mSplit);
    return result;
}

void EECPAttackSubGroup::FUN_0045df96()
{
    GE3DPoint point(0.0f, 0.0f, 0.0f);

    if (mUnknowne4.mTile.GetX() == 0 && mUnknowne4.mTile.GetY() == 0) {
        if (mUnits.size() <= 0 || mPlayer->FUN_0040dcce() <= 0)
            return;
        mUnknowne4.mTile = (*mPlayer->mTowns.begin())->mHull.GetCenter();
        point.SetX((*mPlayer->mTowns.begin())->mHull.GetCenter().GetX() + kHalfTile);
        point.SetY((*mPlayer->mTowns.begin())->mHull.GetCenter().GetY() + kHalfTile);
    } else {
        point.SetX(mUnknowne4.mTile.GetX() + kHalfTile);
        point.SetY(mUnknowne4.mTile.GetY() + kHalfTile);
    }
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (!mUnits[i]->FUN_004447a1()) {
            EEComplexUnit *unit = mUnits[i]->mUnit;
            EEUGLocation *goal = new EEUGLocation(point, true, true, false, 0.0f, false, 0);

            if (!FUN_0045cbea(unit, goal, 0, kStatePrepareToMove))
                delete goal;
        }
    mTask.mLocation = mUnknowne4;
}

void EECPAttackSubGroup::FUN_0045e0ff(std::vector<WayPart> &way)
{
    mWay.clear();
    for (U32 i = 0; i < way.size(); i++)
        mWay.push_back(way[i]);
}

void EECPAttackSubGroup::FUN_0045e148()
{
    Passable_0061e60c passable;
    U32 count3 = 0;
    U32 count4 = 0;

    SPEND(2, mUnits.size());
    mUnknown20.clear();
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        passable.Clear();
        GetUnit(i)->mUnit->mClass->FUN_0061e60c(GetUnit(i)->GetUnit(), passable);
        if (passable.mIsPassable[3])
            count3++;
        if (passable.mIsPassable[4])
            count4++;
    }
    if (count4 == mUnits.size())
        mUnknown20.push_back(4);
    if (count3 == mUnits.size())
        mUnknown20.push_back(3);
}

bool EECPAttackSubGroup::FUN_0045e25a(U32 time)
{
    EECPILocation here;
    bool isSo = false;

    if (mTask.mUnknown28 == kTaskAttack && mTask.mUnknown30) {
        if ((mSearch != NULL && !mSearch->mIsDone) || mWay.size() != 0)
            isSo = false;
        else {
            FUN_0044e7cb(here);
            isSo = mTask.mLocation.mTile.DistanceToSquared(here.mTile) <= 64;
            if (!isSo && mState == kGroupState2004)
                isSo = true;
            if (isSo)
                isSo = EEWorld::DAT_00918300.GetInfluence()->FUN_004446ef(FUN_004447b7()->GetPlayerNumber(), mTask.mLocation.mTile) != 0;
#ifdef PORT
            if (isSo && mPlayer->PlaysFair())
                isSo = mPlayer->GetKnownStrength(FUN_004447b7()->GetPlayerNumber(), mTask.mLocation.mTile, 0) != 0;
#endif
            if (isSo)
                isSo = FUN_0045c5f0() == DAT_00917bc8.GetContinentAt(mTask.mLocation.mTile);
        }
    }
    return isSo;
}

bool EECPAttackSubGroup::FUN_0045e325()
{
    U2DPoint<S32> here;
    U2DPoint<S32> nearest;
    bool isSo = false;

    if (!mPlayer->mHasAttacked && mTargets.size() != 0 && mPlayer->mDifficulty != 2 && !mPlayer->FUN_00431141()
        && !mPlayer->mIgnoresHumansLevel
        && (!mTask.mUnknown30
            || (mTask.mUnknown2c != 3 && mTask.mUnknown28 != kTaskGuardUnit && mTask.mUnknown28 != kTaskGuardPlace
                && mTask.mUnknown28 != kTaskKillUnit))) {
        EETown *town;

        FUN_0045a524(here, true, false);
        town = mPlayer->FUN_0055691a(here, nearest);
        if (town == NULL || (!town->FUN_0040dd2e(here) && here.DistanceToSquared(nearest) > 36)) {
            isSo = true;
            for (S32 i = mPlayer->mAllies.size() - 1; i >= 0 && isSo; i--)
                if (mPlayer->GetAlly(i) != NULL && mPlayer->GetAlly(i) != mPlayer) {
                    nearest.SetXY(0, 0);
                    town = At(mPlayer->mAllies, i)->FUN_0055691a(here, nearest);
                    if (town != NULL)
                        isSo = !town->FUN_0040dd2e(here) && here.DistanceToSquared(nearest) > 36;
                }
        }
    }
    return isSo;
}

bool EECPAttackSubGroup::FUN_0045e4f9(U32 time)
{
    EECPILocation here;
    bool isSo = false;

    if ((mTask.mUnknown28 == kTaskGuard || mTask.mUnknown28 == kTaskGuardUnit || mTask.mUnknown28 == kTaskGuardPlace)
        && mTask.mUnknown30) {
        isSo = mState != kGroupFights && (mSearch == NULL || !FUN_0044e57e()) && mWay.size() == 0;
        if (isSo) {
            FUN_0044e7cb(here);
            isSo = mTask.mLocation.mTile.DistanceToSquared(here.mTile) <= 64;
            if (!isSo && mState == kGroupState2004)
                isSo = true;
            if (isSo)
                isSo = mState != kGroupGuards;
        }
    }
    return isSo;
}

bool EECPAttackSubGroup::FUN_0045e59c(U32 time)
{
    EECPILocation place;
    bool isSo = false;

    if ((mTask.mUnknown28 == kTaskAttackUnit || mTask.mUnknown28 == kTaskKillUnit) && mTask.mUnknown30) {
        if (FUN_0044e57e() || mWay.size() != 0)
            isSo = false;
        else
            isSo = true;
        if (isSo) {
            place.FUN_0047c859(mTask.mTarget);
            if (place.mTile.GetX() != 0 || place.mTile.GetY() != 0)
                isSo = mTask.mLocation.mTile.DistanceToSquared(place.mTile) >= 64;
        }
    }
    return isSo;
}

bool EECPAttackSubGroup::FUN_0045e617()
{
    EECPILocation here;
    bool isSo = false;

    if (mTask.mUnknown30) {
        FUN_0044e7cb(here);

        EEAIPathSubSector *sector = mTask.mLocation.FUN_0044f641();

        if (here.FUN_0044f641() != sector || mTask.mLocation.FUN_0047c5c6(here))
            isSo = true;
    }
    return isSo;
}

void EECPAttackSubGroup::FUN_0045e672(U32 time)
{
    EECPILocation here;

    FUN_0044e7cb(here);
    if (!here.FUN_0047c59b(mTask.mLocation)) {
        FUN_0045d53b(mTask.mLocation);
        mNextGuard = gPhysicsThread->FUN_005531c2(10000, 120000) + time;
    }
}

void EECPAttackSubGroup::FUN_0045e6d1(U32 state, U32 time)
{
    mState = state;
    switch (state) {
    case kGroupIdle:
        if (mUnits.size() > 0 && !mTask.mUnknown30)
            mGroup->FUN_004564fb(this);
        break;
    case kGroupAsks:
        break;
    case kGroupGathers:
        FUN_0045bd56();
        mGatherUntil = time + 30000;
        break;
    case kGroupLeaves:
        FUN_0045cc81();
        break;
    case kGroupSplits:
        FUN_0045bb4c(true);
        break;
    case kGroupGoes:
        FUN_0045d347();
        break;
    case kGroupGoesAgain:
        FUN_0045bbb7(false);
        break;
    case kGroupAttacks:
        FUN_0045bbb7(false);
        break;
    case kGroupFights:
        break;
    case kGroupRetreats:
        FUN_00459de3();
        FUN_0045a238();
        break;
    case kGroupState4000:
    case kGroupState4001:
    case kGroupState5000:
    case kGroupState6001:
        break;
    case kGroupGuards:
        FUN_0045e672(time);
        break;
    case kGroupFollows:
        FUN_0045ec4e(time);
        break;
    case kGroupReturns:
        FUN_0045df96();
        break;
    default:
        FUN_0045cc43(kUnitNoGroupState);
        return;
    case kGroupPatrols:
        FUN_0045a11d();
        FUN_0045d53b(mTask.mLocation);
        break;
    case kGroupState10001:
    case kGroupState10002:
    case kGroupState10003:
        break;
    }
    FUN_0045cc43(state);
}

bool EECPAttackSubGroup::FUN_0045e888(U32 condition, U32 time)
{
    bool isSo = false;

    switch (condition) {
    case kGroupIfAlways:
        isSo = true;
        break;
    case kGroupIfHasUnits:
        isSo = FUN_00459aad();
        break;
    case kGroupIfGathered:
        isSo = FUN_00459add();
        break;
    case kGroupIfTaskGoesOn:
        isSo = FUN_0045f1a3(time);
        break;
    case kGroupIfHome:
        isSo = mUnits.empty() || FUN_0045c821(mUnknowne4);
        break;
    case kGroupIfHasTargets:
        isSo = FUN_0045b1c9() > 0;
        break;
    case kGroupIfAnyUnit:
    case kGroupIfAnyUnitToo:
        isSo = mUnits.size() != 0;
        break;
    case kGroupIfNotThere:
        isSo = FUN_0045e617();
        break;
    case kGroupIfSplit:
        isSo = mUnits.size() > 0 && FUN_0045ccc3();
        break;
    case kGroupIfNoneCame:
        isSo = mUnknown188 != NULL && mUnknown188->FUN_00444767();
        break;
    case kGroupIfRetreats:
        isSo = FUN_0045e325();
        break;
    case kGroupIfTarget:
        isSo = mTask.mUnknown30 && mTask.mUnknown28 == kTaskAttackUnit && mTask.mTarget != NULL;
        break;
    case kGroupIfNever:
        isSo = false;
        break;
    case kGroupIfGuards:
        if (mTask.mUnknown30)
            switch (mTask.mUnknown28) {
            case kTaskGuard:
            case kTaskGuardPlace:
            case kTaskGuardUnit:
                isSo = true;
            }
        break;
    case kGroupIfReturns:
        isSo = mUnits.empty() || (mTask.mUnknown30 && mTask.mUnknown28 == kTaskReturn);
        break;
    case kGroupIfTargetNear:
        isSo = FUN_0045c9ce();
        break;
    case kGroupIfAttackOver:
        isSo = !FUN_0045f234(time);
        break;
    case kGroupIfDay:
        isSo = EEWorld::DAT_00918300.mTimeOfDay >= 0.5f;
        break;
    case kGroupIfNotSeen:
        isSo = FUN_0045c48b();
        break;
    case kGroupIfThere:
        isSo = FUN_0045c821(mTask.mLocation);
        break;
    }
    return isSo;
}

void EECPAttackSubGroup::FUN_0045eae7()
{
    if (mTargets.size() > 0)
        for (U32 i = 0; i < mTargets.size() - 1; i++)
            for (U32 j = i + 1; j < mTargets.size(); j++)
                if (mTargets[i]->mUnit->FUN_00406d5e(mTargets[j]->mUnit) <= 1.8f) {
                    mTargets[i]->mUnknownc++;
                    mTargets[j]->mUnknownc++;
                }
}

void EECPAttackSubGroup::FUN_0045eb89(U32 time)
{
    mNextUpdate = time + 2000;
}

bool EECPAttackSubGroup::FUN_0045eb9b(const EECPAGTask &task)
{
    return task.mUnknown30;
}

void EECPAttackSubGroup::FUN_0045eba5()
{
    EECPPersonnel *personnel = mGroup->mCommander->mPersonnel;

    SPEND(1, mUnits.size());
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        if (GetUnit(i)->mUnit != NULL) {
            FUN_0045a012(mUnits[i]);
            mUnits[i]->FUN_00406d8f();
            personnel->FUN_00483a4d(GetUnit(i)->mUnit);
        }
        mUnits[i]->Dereference();
    }
    mUnits.clear();
}

void EECPAttackSubGroup::FUN_0045ec4e(U32 time)
{
    EECPILocation place;

    SPEND(39, mUnits.size());
    mNextFollow = gPhysicsThread->FUN_005531c2(15000, 70000) + time;
    place = mTask.mLocation;
    if (mTask.mTarget != NULL) {
        if (mTask.mTarget->mUnknown1d8 == NULL) {
            if (mTask.mTarget->mTileX != kOffTheMap)
            {
                place.mTile.SetX(mTask.mTarget->mTileX);
                place.mTile.SetY(mTask.mTarget->mTileY);
            }
            else
                place.mTile = U2DPoint<S32>(UMFloor(mTask.mTarget->mUnknown124.GetX()),
                                            UMFloor(mTask.mTarget->mUnknown124.GetY()));
        } else if (mTask.mTarget->mUnknown1d8->mTileX != kOffTheMap)
        {
            place.mTile.SetX(mTask.mTarget->mUnknown1d8->mTileX);
            place.mTile.SetY(mTask.mTarget->mUnknown1d8->mTileY);
        }
        else
            place.mTile.SetXY(UMFloor(mTask.mTarget->mUnknown1d8->mUnknown124.GetX()),
                              UMFloor(mTask.mTarget->mUnknown1d8->mUnknown124.GetY()));
        mTask.mLocation = place;
    }
    if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTask.mLocation.mTile) != NULL)
        FUN_0045d53b(mTask.mLocation);
}

bool EECPAttackSubGroup::FUN_0045edac(EEComplexUnit *old, EEComplexUnit *unit)
{
    bool isDone = false;

    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mUnit == old) {
            mUnits[i]->FUN_0046136f(unit);
            isDone = true;
            break;
        }
    return isDone;
}

bool EECPAttackSubGroup::FUN_0045edf6(U32 time)
{
    bool isDone = false;

    switch (mTask.mUnknown28) {
    case kTaskGuard:
    case kTaskGuardPlace:
    case kTaskGuardUnit:
        isDone = FUN_0045e4f9(time);
        if (isDone)
            FUN_0045e6d1(kGroupGuards, time);
        break;
    case kTaskAttack:
        isDone = FUN_0045e25a(time);
        if (isDone)
            FUN_0045e6d1(kGroupAttacks, time);
        break;
    case kTaskFor6000:
        isDone = Slot1B4(time);
        if (isDone)
            FUN_0045e6d1(kGroupState6000, time);
        break;
    case kTaskFor6003:
        isDone = Slot1AC(time);
        if (isDone)
            FUN_0045e6d1(kGroupState6003, time);
        break;
    case kTaskFor6005:
        isDone = Slot1A0(time);
        if (isDone)
            FUN_0045e6d1(kGroupState6005, time);
        break;
    case kTaskAttackUnit:
    case kTaskKillUnit:
        isDone = FUN_0045e59c(time);
        if (isDone)
            FUN_0045e6d1(kGroupFollows, time);
        break;
    case kTaskReturn:
        isDone = mTask.mUnknown30;
        if (isDone)
            FUN_0045e6d1(kGroupReturns, time);
        break;
    }
    return isDone;
}

bool EECPAttackSubGroup::FUN_0045ef36(EEComplexUnit *unit)
{
    bool isDone = false;

    if (unit != NULL) {
        isDone = FUN_0045d814(unit->GetUnitID());
        if (isDone && mUnits.size() > 0)
            FUN_0045d7bb();
    }
    return isDone;
}

void EECPAttackSubGroup::FUN_0045ef78(U32 time)
{
    S32 i;

    for (i = mTargets.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = At(mTargets, i)->mUnit;
        bool isLost = unit->mPlayer == mPlayer || mPlayer->mIsEnemy[unit->mPlayer->mPlayerNumber] == 0
                      || unit->mHitPoints <= 0 || unit->mTileX == kOffTheMap;

        // on Hard it doesn't matter whether the player sees it, only that it isn't hidden
        if (!isLost && (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer)))
            isLost = !FUN_00631b64(unit, mPlayer, true);
        if (isLost) {
            EECPASTargetUnit *target = mTargets[i];

            mTargets.erase(mTargets.begin() + i);
            EECPASTargetUnit::FUN_0045b4cb(target);
        }
    }
    for (i = mLesserTargets.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = GetLesserTarget(i)->mUnit;
        bool isLost = unit->mPlayer == mPlayer || mPlayer->mIsEnemy[unit->mPlayer->mPlayerNumber] == 0
                      || unit->mHitPoints <= 0 || unit->mTileX == kOffTheMap;

        // on Hard it doesn't matter whether the player sees it, only that it isn't hidden
        if (!isLost && (unit->IsHidden() || IS_BOUND_TO_SIGHT(mPlayer)))
            isLost = !FUN_00631b64(unit, mPlayer, true);
        if (isLost) {
            EECPASTargetUnit *target = mLesserTargets[i];

            mLesserTargets.erase(mLesserTargets.begin() + i);
            EECPASTargetUnit::FUN_0045b4cb(target);
        }
    }
}

void EECPAttackSubGroup::FUN_0045f154(U32 time)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EECPAttackSubGroupUnit *unit = mUnits[i];

        if (unit->mUnit->mHitPoints > 0 && !unit->mUnknown82 && unit->mNextUpdate <= time)
            unit->FUN_004637de(time);
    }
}

bool EECPAttackSubGroup::FUN_0045f1a3(U32 time)
{
    bool goesOn = mTask.mUnknown30;

    if (goesOn) {
        switch (mTask.mUnknown28) {
        case kTaskAttack:
            goesOn = FUN_0045f234(time);
            break;
        case kTaskFor6005:
            goesOn = Slot1C8(time);
            break;
        case kTaskGuard:
        case kTaskGuardPlace:
        case kTaskGuardUnit:
            goesOn = FUN_0045f4f5(time);
            break;
        case kTaskFor6003:
            goesOn = Slot1D0(time);
            break;
        case kTaskAttackUnit:
        case kTaskKillUnit:
            goesOn = FUN_0045f6f5(time);
            break;
        default:
            goesOn = true;
        }
        mTask.mUnknown30 = goesOn;
    }
    return goesOn;
}

bool EECPAttackSubGroup::FUN_0045f234(U32 time)
{
    bool goesOn;
    U2DRectangle<S32> area;
    U2DPoint<S32> here;

    SPEND(2, mUnits.size());
    goesOn = EEWorld::DAT_00918300.GetInfluence()->FUN_004446ef(mTask.GetPlayerNumber(), mTask.mLocation.mTile) != 0;
#ifdef PORT
    if (mPlayer->PlaysFair())
        goesOn = mPlayer->GetKnownStrength(mTask.GetPlayerNumber(), mTask.mLocation.mTile, 0) != 0;
#endif
    if (!goesOn) {
        EECPIntelligencePlayerFile *file = FUN_0044e55f();

        if (file != NULL && file->mBuildingCount != 0)
            goesOn = false;
        else if (file != NULL && mTask.mLocation.mTile.GetX() != kOffTheMap) {
            area.SetTopLeft(EEWorld::DAT_00918300.GetInfluence()->FUN_0046138c(mTask.mLocation.mTile));
            area.SetBottomRight(area.GetTopLeft());
            here = area.GetTopLeft();
            here.SetXY(here.GetX() - 2, here.GetY() - 2);
            area.SetTopLeft(here);
            here = area.GetBottomRight();
            here.SetXY(here.GetX() + 2, here.GetY() + 2);
            area.SetBottomRight(here);
            goesOn = EEWorld::DAT_00918300.GetInfluence()->FUN_004a0389(mTask.GetPlayerNumber(), area) != 0;
#ifdef PORT
            if (mPlayer->PlaysFair())
                goesOn = mPlayer->GetKnownStrength(mTask.GetPlayerNumber(), mTask.mLocation.mTile, 2) != 0;
#endif
        }
    }
    if (goesOn) {
        if (mTargets.size() == 0) {
            here = FUN_0045c904();
            if (here.GetX() != kOffTheMap
                && (here.DistanceToSquared(mTask.mLocation.mTile) <= 64
                    || DAT_00917bc8.GetSubSectorAt(here) == DAT_00917bc8.GetSubSectorAt(mTask.mLocation.mTile)))
                goesOn = false;
        }
        if (goesOn) {
            if (mUnits.size() != 0 && mUnits.size() == mStats.mUnknown24)
                goesOn = false;
            else
                goesOn = true;
        }
    } else if (mTask.mLocation.FUN_0044e547()) {
        goesOn = true;
        if (mTargets.size() == 0) {
            here = FUN_0045c904();
            if (here.GetX() != kOffTheMap
                && (here.DistanceToSquared(mTask.mLocation.mTile) <= 64
                    || DAT_00917bc8.GetSubSectorAt(here) == DAT_00917bc8.FUN_0044f62e(mTask.mLocation.mTile)))
                goesOn = false;
        }
        if (goesOn) {
            if (mUnits.size() != 0 && mUnits.size() == mStats.mUnknown24)
                goesOn = false;
            else
                goesOn = true;
        }
    }
    return goesOn;
}

bool EECPAttackSubGroup::FUN_0045f4f5(U32 time)
{
    U2DRectangle<S32> area;
    bool goesOn = true;

    SPEND(13, mUnits.size());
    if (mTask.mLocation.mArea != 0)
        goesOn = DAT_00917bc8.FUN_004111f6(mTask.mLocation.mArea) != NULL;
    if (goesOn && FUN_0045c821(mTask.mLocation) && mNextGuard < time)
        switch (mTask.mUnknown28) {
        case kTaskGuardPlace:
            goesOn = false;
            if (EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(mTask.mLocation.mTile) != NULL) {
                area.SetTopLeft(EEWorld::DAT_00918300.GetInfluence()->FUN_0046138c(mTask.mLocation.mTile));
                area.SetBottomRight(area.GetTopLeft());

                U2DPoint<S32> from = area.GetTopLeft();

                area.SetTopLeft(U2DPoint<S32>(from.GetX() - 2, from.GetY() - 2));

                U2DPoint<S32> to = area.GetBottomRight();

                area.SetBottomRight(U2DPoint<S32>(to.GetX() + 2, to.GetY() + 2));
                goesOn = EEWorld::DAT_00918300.GetInfluence()->FUN_004a0651(mPlayer->GetPlayerNumber(), area, true) != 0;
#ifdef PORT
                if (mPlayer->PlaysFair())
                    goesOn = mPlayer->GetKnownStrength(-1, mTask.mLocation.mTile, 2) != 0;
#endif
                if (goesOn)
                    mNextGuard = gPhysicsThread->FUN_005531c2(10000, 120000) + time;
            }
            break;
        case kTaskGuardUnit:
            mNextGuard = gPhysicsThread->FUN_005531c2(10000, 120000) + time;
            goesOn = mTask.mTarget != NULL && mTask.mTarget->mHitPoints > 0;
            break;
        default:
            if (gPhysicsThread->mRandom.Generate() > 0.5f && (mTask.mUnknown2c == 1 || mTask.mUnknown2c == 0))
                goesOn = false;
            else {
                goesOn = true;
                mNextGuard = gPhysicsThread->FUN_005531c2(10000, 120000) + time;
            }
        }
    return goesOn;
}

bool EECPAttackSubGroup::FUN_0045f6f5(U32 time)
{
    if (mTask.mTarget != NULL && mTask.mTarget->mHitPoints > 0)
        return true;
    return false;
}

void EECPAttackSubGroup::FUN_0045f70e(U32 time)
{
    mUnknown1b0 = gPhysicsThread->FUN_005531c2(3000, 22000) + time;
}

EECPAttackSubGroup::WayPart &EECPAttackSubGroup::WayPart::operator=(const WayPart &other)
{
    mTile = other.mTile;
    mKind = other.mKind;
    return *this;
}

void EECPAttackSubGroup::FUN_0044e7cb(EECPILocation &place)
{
    U2DPoint<S32> tile;
    bool isSomewhere = FUN_0045a524(tile, true, false);

    place.Clear();
    if (isSomewhere)
        place.mTile = tile;
}

// the same code as others, which the linker folds
bool EECPAttackSubGroup::Slot9C()
{
    return false;
}

KEPT EECPAttackSubGroup::SlotA8()
{
    return 0.0f;
}

KEPT EECPAttackSubGroup::SlotAC()
{
    return 0.0f;
}

KEPT EECPAttackSubGroup::SlotB0()
{
    return 0.0f;
}

KEPT EECPAttackSubGroup::SlotB4()
{
    return 0.0f;
}

bool EECPAttackSubGroup::SlotBC()
{
    return false;
}

void EECPAttackSubGroup::Slot118(EEComplexUnit *)
{
}

void EECPAttackSubGroup::Slot138(EEComplexUnit *)
{
}

void EECPAttackSubGroup::Slot140()
{
}

void EECPAttackSubGroup::Slot184()
{
}

void EECPAttackSubGroup::Slot198()
{
}

bool EECPAttackSubGroup::Slot1A0(U32)
{
    return false;
}

bool EECPAttackSubGroup::Slot1AC(U32)
{
    return false;
}

bool EECPAttackSubGroup::Slot1B4(U32)
{
    return false;
}

bool EECPAttackSubGroup::Slot1C8(U32)
{
    return true;
}

bool EECPAttackSubGroup::Slot1D0(U32)
{
    return false;
}

EEComplexUnit *EECPAttackSubGroup::FUN_00409883(U32 index) const
{
    return index < mUnits.size() ? mUnits[index]->mUnit : NULL;
}
