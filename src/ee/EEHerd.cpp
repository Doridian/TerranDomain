// EEHerd: animals of a kind that stay together. Its file's name isn't known.
#define GE3DPOINT_ASSIGN_IMPORTED    // the DLL's operator= of GE3DPoint
#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEHerd.h"
#include "../common/Spend.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEAIContinentManager.h"
#include "EEAnimal.h"
#include "EEAutoPathRequest.h"
#include "EEComplexUnit.h"
#include "EEFCircle.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUGAttackUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"
#include "../common/Fixes.h"

#include <algorithm>

// never used
const UString EEHerd::DAT_008cf750("EEHerd-SaveLoadData");

const S32 kSmallRange = 4;                      // in tiles, both ways
const S32 kMostYoung = 2;                       // of one animal
const S32 kTries = 15;
const U32 kNoUnit = 0xffffffff;
const U32 kTick = 1000;
const U32 kHuntTick = 2000;
const U32 kBeforeGrowing = 4000;
const float kNearShip = 9.0f;                   // squared, in tiles

// of dbanimals (our names)
enum {
    kAnimalCirclingShips = 10,
    kAnimalFollowingShips = 11
};

// rows of dbobjects
enum {
    kFishFirst = 0x6c,
    kFishSecond = 0x6d,
    kFishThird = 0xd3
};

inline bool IsUnderWay(EEComplexUnit *unit)
{
    return unit->GetWaypointCount() > 1;
}

// What a herd goes to: a unit of a player's (our names)
struct IsHerdTarget {
    IsHerdTarget(U16 continent, bool isFish, bool isUnderWay)
        : mContinent(continent), mIsFish(isFish), mIsUnderWay(isUnderWay)
    {
    }
    bool operator()(EEComplexUnit *unit) const
    {
        return (unit->mClass->mTerrain & 4) && DAT_00917bc8.IsOnMap(unit->mTileX, unit->mTileY) ? FUN_0049ff5f(unit) : false;
    }
    bool FUN_0049ff5f(EEComplexUnit *unit) const;

    U16 mContinent;                             // 0 for any
    bool mIsFish;
    bool mIsUnderWay;                           // it has more than one waypoint
};

inline bool IsHerdTarget::FUN_0049ff5f(EEComplexUnit *unit) const
{
    EEUnitClass *unitClass = unit->mClass;

    if ((mIsFish ? unitClass->mIndex >= kFishFirst && (unitClass->mIndex <= kFishSecond || unitClass->mIndex == kFishThird)
                 : unitClass->mClassType != 10 && unitClass->mClassType != 27 && unit->GetPlayer()->mPlayerNumber != 0)
        && (mContinent == 0 || DAT_00917bc8.FUN_0041e111(unit) == mContinent) && (!mIsUnderWay || IsUnderWay(unit))
        && unit->mHitPoints > 0)
        return true;
    return false;
}

// Another herd that this one hunts (our names)
struct IsPrey {
    IsPrey(EEHerd *herd) : mHerd(herd) {}
    bool operator()(const EEHerd *other) const
    {
        bool result = false;

        if (other != mHerd && other->mAnimal != mHerd->mAnimal && other->mUnknowna4 != NULL
            && !other->mUnknowna4->mField_b9 && other->mContinent == mHerd->mContinent)
            result = true;
        return result;
    }

    EEHerd *mHerd;
};

EEHerd::EEHerd()
{
    mLeader = NULL;
    mTarget = NULL;
    mPathRequest = NULL;
    FUN_0049d31b();
}

EEHerd::EEHerd(EEPlayer *player, S32 animal, U16 number)
{
    mLeader = NULL;
    mPathRequest = NULL;
    mTarget = NULL;
    FUN_0049d31b();
    mPlayer = player;
    mUnknownf6 = number;
    mAnimal = animal;
    mUnknowna4 = EEAnimal::FUN_004a00a2(animal);
    mPathRequest = NULL;
    mReach = mUnknowna4->mField_cc * mUnknowna4->mField_cc;
    mHasYoung = mUnknowna4->mField_78;
    if (mHasYoung)
        mNextBirth = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_7c(), mUnknowna4->GetField_80());
    mMostUnits = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_70(), mUnknowna4->GetField_74());
    SPEND(1, mTiles.Size());
}

EEHerd::~EEHerd()
{
    FUN_0049d31b();
}

bool EEHerd::FUN_0049c882(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    bool result = false;

    if (mTiles.Size() != 0 || FUN_0049efdb(unit)) {
        result = true;
        if (unit->mGrowthRate != 1.0f)
            mYoungCount++;
        mContinent = DAT_00917bc8.FUN_0041e111(unit);
        unit->Reference();
        unit->SetHerd(this);
        mUnits.push_back(unit);
        mUnknownf9 = unit->mUpgrade->mUnknown160;
        if (gPhysicsThread != NULL)
            unit->SetUnknown310(gPhysicsThread->GetTime() + gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_b0(), mUnknowna4->GetField_b4()));
        else
            unit->SetUnknown310(unit->mUnknown310 + mUnknowna4->GetField_b0());
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            tiles.push_back(U2DPoint<S32>(mUnits[i]->GetTileX(), mUnits[i]->GetTileY()));
        FUN_0049ef73(unit->mUpgrade->mGraphic, unit->mUnitID);
        if (unit->mGrowthRate == 1.0f || (mRange.GetWidth() <= kSmallRange && mRange.GetHeight() <= kSmallRange))
            FUN_00411242(tiles);
        if (unit->mUnknown344)
            mUnknownc4 = kHerdLeaves;
    }
    SPEND(4, mTiles.Size());
    return result;
}

void EEHerd::FUN_0049ca4a(EEComplexUnit *unit)
{
    EEComplexUnit *attacker = unit->mUnknown1dc;
    std::vector<EEComplexUnit *> units;

    units.push_back(unit);
    if (!unit->mUnknown200->mUnknowna4->mField_b9 || gPhysicsThread->mRandom.Generate() < 0.75f) {
        unit->mClass->FUN_00620687(unit);
    } else if (attacker != NULL && unit->mClass->mAttack > 0) {
        S32 ammoType = unit->mClass->mAmmoType;
        S32 family = attacker->mClass->mFamily;

        if (attacker->mClass->FUN_00605664() && DAT_008d200c[family][ammoType] > 0.0f)
            FUN_0049cb32(attacker, units);
    }
    unit->LetGoOfUnknown1dc();
}

void EEHerd::FUN_0049cb32(EEUnit *target, const std::vector<EEComplexUnit *> &units)
{
    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEUGAttackUnit *goal = new EEUGAttackUnit(units[i], target, true);
        if (!FUN_0049de9d(units[i], goal, false, kStateInitialAttackState) && goal != NULL)
            delete goal;
    }
}

bool EEHerd::FUN_0049cbb1(EEComplexUnit *unit, const U2DPoint<S32> &tile)
{
    bool result = false;
    RTSTile *there = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile);

    if (there != NULL) {
        result = unit->mClass->mCanEnter[there->mTerrainType];
        for (RTSTUnitList *item = there->mFirstUnit; item != NULL && result == true; item = item->mNext) {
            EEUnit *standing = (EEUnit *)item->mUnit;
            EEComplexUnit *other = standing->mComplexUnit;

            result = standing->FUN_006167c7(unit);
            if (result == true && other != NULL && unit->mUnknown1e4 != other && FUN_004a00b0(other)
                && other->mUnknown1e4 != unit)
                result = false;
        }
    }
    return result;
}

bool EEHerd::FUN_0049cc37()
{
    std::vector<EEComplexUnit *> ships;
    std::vector<EEComplexUnit *> units;
    std::vector<EEFormationSlot> slots;
    GE3DPoint middle(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    bool result;
    EEAIContinent *continent = DAT_00917bc8.mContinents[mContinent];

    if (continent != NULL && continent->mKind == kContinentWater
        && !(mTarget != NULL && mTarget->mTileX != kOffTheMap && mTarget->GetWaypointCount() > 1 && mTarget->mHitPoints > 0)) {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        FUN_00488b73(continent->mHull.GetBounds(), ships, IsHerdTarget(mContinent, false, true), false);
        if (ships.size() > 0) {
            mTarget = ships[gPhysicsThread->FUN_004605b6(ships)];
            mTarget->Reference();
            mTargetTile = mTarget->GetTilePoint();
        }
    }
    if (mTarget != NULL && mTarget->mTileX != kOffTheMap && mTarget->GetWaypointCount() > 1 && mTarget->mHitPoints > 0) {
        result = true;
        EEFInwardCircle *circle = dynamic_cast<EEFInwardCircle *>(EEFormation::FUN_004d7cfc(kFormationInwardCircle));

        units = mUnits;
        mTarget->FUN_00616b0c(middle);
        circle->SetLocation(middle);
        circle->SetLeastRadius(gPhysicsThread->FUN_005531a8(1.25f, 2.75f));
        circle->FUN_004d7235(units, slots);
        while (!units.empty()) {
            EEComplexUnit *unit = units.back();

            if (unit->mTileX != kOffTheMap && !unit->mUnknown33b) {
                float facing = 0.0f;
                bool shouldFace = false;

                if (unit->FUN_00406d5e(mTarget) > kNearShip && slots.size() > 0) {
                    S32 slot = gPhysicsThread->FUN_004605b6(slots);

                    place.Copy(slots[slot].mLocation);
                    shouldFace = true;
                    facing = slots[slot].mFacing;
                } else {
                    S32 waypoint = gPhysicsThread->FUN_005531c2(1, 7);

                    if (waypoint >= mTarget->GetWaypointCount())
                        waypoint = mTarget->GetWaypointCount();
                    place.Copy(mTarget->mWaypoints[waypoint].mLocation);
                }
                EEUGLocation *goal = new EEUGLocation(place, true, true, shouldFace, facing, false, 0);
                if (!FUN_0049de9d(unit, goal, false, kStatePrepareToMove) && goal != NULL)
                    delete goal;
            }
            units.pop_back();
        }
    } else {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        result = false;
    }
    return result;
}

bool EEHerd::FUN_0049cfbb(const U2DPoint<S32> &tile, U32 distance)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEFormationSlot> slots;
    EEFInwardCircle *circle = dynamic_cast<EEFInwardCircle *>(EEFormation::FUN_004d7cfc(kFormationInwardCircle));
    GE3DPoint middle;
    bool result = false;

    middle.SetZ(0.0f);
    middle.SetX(tile.GetX() + 0.5f);
    middle.SetY(tile.GetY() + 0.5f);
    if (EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile) != NULL) {
        KEPT height = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetZ(tile.GetX(), tile.GetY());

        if (height < 0.0f)
            middle.SetZ(height * 0.5f);
    }
    if (DAT_00917bc8.IsOnMap(tile.GetX(), tile.GetY())
        && DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY()) == mContinent) {
        units = mUnits;
        circle->SetLocation(middle);
        circle->mLeastRadius = distance;
        circle->FUN_004d7235(units, slots);
        while (!units.empty()) {
            if (units.back()->mTileX != kOffTheMap && !units.back()->mUnknown33b) {
                result = true;
                for (S32 i = slots.size() - 1; i >= 0; i--) {
                    EEUGLocation *goal = new EEUGLocation(slots[i].mLocation, true, false, true, slots[i].mFacing, false, 0);
                    if (!FUN_0049de9d(units.back(), goal, true, kStatePrepareToMove) && goal != NULL)
                        delete goal;
                }
            }
            units.pop_back();
        }
    }
    circle->Dereference();
    SPEND(4, mTiles.Size());
    return result;
}

bool EEHerd::FUN_0049d216()
{
    std::vector<EEComplexUnit *> boats;
    bool result = false;
    EEAIContinent *continent = DAT_00917bc8.FUN_0042c48a(mContinent);

    if (continent != NULL && continent->mKind == kContinentWater) {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        FUN_0049de02(mContinent, boats);
        if (boats.size() > 0) {
            mTarget = boats[gPhysicsThread->FUN_004605b6(boats)];
            mTarget->Reference();
            mTargetTile = mTarget->GetTilePoint();
            result = FUN_0049cfbb(mTarget->GetTilePoint(), gPhysicsThread->FUN_005531c2(2, 5));
        }
    }
    SPEND(4, mTiles.Size());
    return result;
}

void EEHerd::FUN_0049d31b()
{
    FUN_0049e4e4();
    mRange.Clear();
    mTargetTile.SetXY(0, 0);
    mUnknowna4 = NULL;
    mPlayer = NULL;
    if (mPathRequest != NULL) {
        DAT_00917d00.FUN_004a351e(mPathRequest);
        mPathRequest->Dereference();
        mPathRequest = NULL;
    }
    if (mLeader != NULL)
        mLeader->FUN_004fcad3();
    mLeader = NULL;
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
    mYoungCount = 0;
    mUnknown94.SetXY(0, 0);
    mUnknownb8 = 0.0f;
    mNextHunt = 0;
    mAreaID = 0;
    mUnknownc4 = kHerdWanders;
    mNextBirth = 0;
    mUnknowne4 = 0;
    mUnknownd4 = 0;
    mUnknownd8 = 0;
    mMostUnits = 0;
    mContinent = 0;
    mUnknownf6 = 0;
    mHasYoung = false;
    mUnknownc8 = 0;
    mLandingEnd = 0;
    mCirclingEnd = 0;
    mAnimal = kNoAnimal;
    mReach = 361;
    mType = kAreaHerd;
    mUnknownf9 = true;
}

void EEHerd::FUN_0049d43e()
{
    EEComplexUnit *best = NULL;

    for (U32 i = 0; i < mUnits.size(); i++)
        if (best != NULL) {
            if (mUnits[i]->mHitPoints > best->mHitPoints)
                best = mUnits[i];
        } else {
            best = mUnits[i];
        }
    if (best != NULL && best != mLeader) {
        if (mUnknowna4->mGraphic != NULL)
            FUN_0049ef73(mUnknowna4->mGraphic, best->mUnitID);
        if (mLeader != NULL)
            FUN_0049ef73(mLeader->mUpgrade->mGraphic, mLeader->mUnitID);
        if (mLeader != NULL)
            mLeader->FUN_004fcad3();
        mLeader = best;
        best->Reference();
    }
    SPEND(8, mTiles.Size());
}

void EEHerd::FUN_00411242(const std::vector<U2DPoint<S32> > &tiles)
{
    U2DPoint<S32> corner;

    EEAIArea::FUN_00411242(tiles);
    if (!EEWorld::DAT_00918300.mUnknownb98 || (mRange.GetWidth() <= kSmallRange && mRange.GetHeight() <= kSmallRange)) {
        mRange = mHull.GetBounds();
        S32 reach = gPhysicsThread->FUN_005531c2((mUnknowna4->GetField_ac() - mUnknowna4->GetField_a8()) / 2, mUnknowna4->GetField_ac());
        U2DPoint<S32> topLeft = mRange.GetTopLeft();
        corner.SetXY(LARGER(topLeft.GetX() - reach, 0), LARGER(topLeft.GetY() - reach, 0));
        mRange.Extend(corner);
        U2DPoint<S32> bottomRight = mRange.GetBottomRight();
        corner.SetXY(bottomRight.GetX() + reach, bottomRight.GetY() + reach);
        mRange.Extend(corner);
    }
    FUN_0049d43e();
}

void EEHerd::FUN_0049d5f7(EEComplexUnit *unit, U32 time)
{
    std::vector<U2DPoint<S32> > taken;
    GE3DPoint place(0.0f, 0.0f, 0.0f);
    U2DPoint<S32> youngTile;
    U2DPoint<S32> tile;
    EEAIArea *area = DAT_00917bc8.FUN_004111f6(mAreaID);
    bool isFound = false;
    S32 i;

    if (unit->mUnknown1e4 == NULL) {
        tile = unit->GetTilePoint();
        U16 continent = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());

        if (area != NULL)
            for (i = 0; i < kTries && !isFound; i++) {
                tile = area->FUN_004115b4();
                isFound = FUN_0049cbb1(unit, tile);
            }
        if (!isFound)
            for (i = 0; i < kTries && !isFound; i++) {
                tile = FUN_0049de43();
                isFound = FUN_0049cbb1(unit, tile);
            }
        if (DAT_00917bc8.IsOnMap(tile.GetX(), tile.GetY())
            && DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY()) == continent) {
            KEPT offset = gPhysicsThread->FUN_005531a8(0.01f, 0.99f);
            place.SetX(tile.GetX() + offset);
            offset = gPhysicsThread->FUN_005531a8(0.01f, 0.99f);
            place.SetY(tile.GetY() + offset);
            EEUGLocation *goal = new EEUGLocation(place, true, !mUnknowna4->GetField_b9(), false, 0.0f, false, 0);
            bool isGoing = FUN_0049de9d(unit, goal, false, kStatePrepareToMove);
            if (!isGoing && goal != NULL)
                delete goal;
            unit->SetUnknown310(gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_b0(), mUnknowna4->GetField_b4()) + time);
            if (isGoing && !unit->mUnknownb4.empty()) {
                U2DPoint<S32> parentsTile(tile);
                S32 top = tile.GetY() - 1 > 0 ? tile.GetY() - 1 : 0;
                S32 left = tile.GetX() - 1 > 0 ? tile.GetX() - 1 : 0;
                S32 size = EEWorld::DAT_00918300.GetMap()->GetSize();
                S32 right = tile.GetX() + 1 < size - 1 ? tile.GetX() + 1 : size - 1;
                S32 bottom = tile.GetY() + 1 < size - 1 ? tile.GetY() + 1 : size - 1;

                for (S32 j = unit->mUnknownb4.size() - 1; j >= 0; j--) {
                    EEComplexUnit *young = unit->mUnknownb4[j];

                    tile = parentsTile;
                    if (young->mGrowthRate > 0.79f) {
                        isFound = false;
                        for (i = 0; i < 5 && !isFound; i++) {
                            youngTile.SetX(gPhysicsThread->FUN_005531c2(0, right - left) + left);
                            youngTile.SetY(gPhysicsThread->FUN_005531c2(0, bottom - top) + top);
                            if (std::find(taken.begin(), taken.end(), youngTile) == taken.end())
                                isFound = FUN_0049cbb1(unit, youngTile);
                        }
                        if (isFound) {
                            taken.push_back(youngTile);
                            tile = youngTile;
                        }
                    }
                    offset = gPhysicsThread->FUN_005531a8(0.01f, 0.99f);
                    place.SetX(tile.GetX() + offset);
                    offset = gPhysicsThread->FUN_005531a8(0.01f, 0.99f);
                    place.SetY(tile.GetY() + offset);
                    goal = new EEUGLocation(place, true, !mUnknowna4->GetField_b9(), false, 0.0f, false, 0);
                    if (!FUN_0049de9d(young, goal, false, kStatePrepareToMove) && goal != NULL)
                        delete goal;
                    // the original's: it's the parent's time, not the young one's
#ifdef PORT
                    if (IsFixed(kFixYoungAnimalsHaveTheirOwnTime))
                        young->SetUnknown310(gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_b0(), mUnknowna4->GetField_b4()) + time);
                    else
#endif
                    unit->SetUnknown310(gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_b0(), mUnknowna4->GetField_b4()) + time);
                }
            }
        }
    }
    SPEND(2, mTiles.Size());
}

EEComplexUnit *EEHerd::FUN_0049da90()
{
    EEComplexUnit *result = NULL;
    EEComplexUnit *least = NULL;
    S32 count = -1;
    S32 i;

    if (gPhysicsThread->FUN_004446a5() <= 0.065f)
        for (i = mUnits.size() - 1; i >= 0; i--)
            if (mUnits[i]->mTileX != kOffTheMap && !mUnits[i]->mUnknown33b && mUnits[i]->mUnknownb4.size() > 0
                && mUnits[i]->mUnknownb4.size() <= kMostYoung) {
                result = mUnits[i];
                count = mUnits[i]->mUnknownb4.size();
                break;
            }
    if (result == NULL) {
        for (i = mUnits.size() - 1; i >= 0; i--)
            if (mUnits[i]->mGrowthRate == 1.0f && mUnits[i]->mTileX != kOffTheMap && !mUnits[i]->mUnknown33b) {
                if (mUnits[i]->mUnknownb4.size() == 0) {
                    result = mUnits[i];
                    count = 0;
                    break;
                }
                least = mUnits[i];
                if (count < 0)
                    count = mUnits[i]->mUnknownb4.size();
                else if (count >= (S32)mUnits[i]->mUnknownb4.size())
                    count = mUnits[i]->mUnknownb4.size();
            }
        if (result == NULL && least != NULL)
            result = least;
    }
    if (count > kMostYoung)
        result = NULL;
    SPEND(8, mTiles.Size());
    return result;
}

void EEHerd::FUN_0049ddb9(std::vector<EEComplexUnit *> &units)
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--)
        if (mUnits[i]->mGrowthRate < 1.0f)
            units.push_back(mUnits[i]);
}

void EEHerd::FUN_0049de02(U16 continent, std::vector<EEComplexUnit *> &units)
{
    IsHerdTarget test(continent, true, false);
    EEAIContinent *there = DAT_00917bc8.FindContinent(mContinent);

    if (there != NULL)
        FUN_00488b73(there->mHull.GetBounds(), units, test, false);
}

U2DPoint<S32> EEHerd::FUN_004115b4()
{
    U2DPoint<S32> tile;
    bool isIn = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (map != NULL)
        for (S32 i = 15; i >= 0 && !isIn; i--) {
            S32 x = gPhysicsThread->FUN_005531c2(0, mHull.GetBounds().GetWidth());
            tile.SetX(mHull.GetBounds().GetLeft() + x);
            S32 y = gPhysicsThread->FUN_005531c2(0, mHull.GetBounds().GetHeight());
            tile.SetY(mHull.GetBounds().GetTop() + y);
            if (map->FUN_0040dd00(tile) != NULL)
                isIn = mHull.FUN_0040dda4(tile);
        }
    if (!isIn)
        tile = EEAIArea::FUN_004115b4();
    return tile;
}

U2DPoint<S32> EEHerd::FUN_0049de43()
{
    S32 x = gPhysicsThread->FUN_005531c2(0, mRange.GetWidth());
    x += mRange.GetLeft();
    S32 y = gPhysicsThread->FUN_005531c2(0, mRange.GetHeight());
    y += mRange.GetTop();
    return U2DPoint<S32>(x, y);
}

bool EEHerd::FUN_0049de9d(EEComplexUnit *unit, EEUnitGoal *goal, bool isLast, S32 state)
{
    bool result = false;

    if (unit != NULL && unit->mHitPoints > 0 && !unit->mUnknown33b && unit->mTileX != kOffTheMap) {
        unit->FUN_005f05bd(goal, isLast, 0);
        unit->EnterState(state);
        result = true;
    }
    return result;
}

void EEHerd::FUN_0049dee8(EEComplexUnit *unit, bool all)
{
    std::vector<EEComplexUnit *> units;
    EEComplexUnit *attacker = unit->mUnknown1dc;

    if (attacker != NULL && unit->mClass->mAttack > 0) {
        S32 ammoType = unit->mClass->mAmmoType;
        S32 family = attacker->mClass->mFamily;

        if (attacker->mClass->FUN_00605664() && DAT_008d200c[family][ammoType] > 0.0f) {
            if (all)
                units = mUnits;
            else
                units.push_back(unit);
            FUN_0049cb32(attacker, units);
        }
    }
}

void EEHerd::FUN_0049df8a(EEComplexUnit *unit)
{
    KEPT growth = unit->GetGrowthRate() + mUnknowna4->GetField_c4();

    unit->FUN_005f0133(1.0f >= growth ? growth : 1.0f);
    unit->SetUnknown314(gPhysicsThread->mTime + mUnknowna4->mField_c8);
    if (unit->mGrowthRate >= 1.0f && unit->mUnknown1e4 != NULL) {
        mYoungCount--;
        unit->mUnknown1e4->FUN_005ee8ec(unit);
        unit->LetGoOfUnknown1e4();
    }
}

bool EEHerd::FUN_0049e022()
{
    std::vector<EEHerd *> herds;
    EEHerd *closest = NULL;
    EEComplexUnit *leader = mLeader != NULL ? mLeader : *mUnits.begin();
    float least = 0.0f;
    S32 i;

    mPlayer->FUN_004a0007(IsPrey(this), herds);
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
    for (i = herds.size() - 1; i >= 0; i--) {
        KEPT distance = herds[i]->FUN_0041135b(this);

        if (least == 0.0f || distance <= least) {
            closest = herds[i];
            least = (float)distance;
        }
    }
    if (closest != NULL) {
        EEComplexUnit *prey = NULL;
#ifdef PORT
        float nearest = 0.0f;
#endif

        // the original's: it doesn't use the distance, and takes the first
        const std::vector<EEComplexUnit *> &units = closest->mUnits;

        for (i = units.size() - 1; i >= 0; i--) {
#ifdef PORT
            float distance = leader->FUN_00406d5e(units[i]);

            if (prey == NULL || distance < nearest) {
                nearest = distance;
                prey = units[i];
            }
#else
            leader->FUN_00406d5e(units[i]);
            prey = units[i];
#endif
        }
        if (prey != NULL)
            FUN_0049f0c3(prey);
    }
    SPEND(2, mTiles.Size());
    return mTarget != NULL;
}

void EEHerd::FUN_0049e158(U32 time)
{
    U32 next = kTick;

    if (mYoungCount != 0) {
        mYoungCount = 0;
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i];

            if (unit->mGrowthRate < 1.0f) {
                mYoungCount++;
                if (unit->mUnknown314 <= time)
                    FUN_0049df8a(unit);
            }
        }
    }
    switch (mUnknownc4) {
    case kHerdWanders:
        next = FUN_0049f5ef(time);
        break;
    case kHerdStalks:
        next = FUN_0049fc11(time);
        break;
    case kHerdHunts:
        next = FUN_0049f4fb(time);
        break;
    case kHerdUnknown4:
        next = FUN_0049f4f3(time);
        break;
    case kHerdFollowsShips:
        next = FUN_0049f333(time);
        break;
    case kHerdCirclesShips:
        next = FUN_0049f405(time);
        break;
    case kHerdLeaves:
        next = FUN_0049f83d(time);
        break;
    }
    mUnknownd4 = time + next;
}

bool EEHerd::FUN_0049e237(EEUnit *unit)
{
    return (unit->mClass->mFamily == 17 || unit->mClass->mFamily == 18)
        && EEAnimal::FUN_004cfad2(unit->mClass->mIndex) != NULL
        && unit->mTileX != kOffTheMap && unit->mTileY != kOffTheMap;
}

S32 EEHerd::FUN_0049e277(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    U32 value = 0;
    S32 result = file.Read(value);

    mUnknowna4 = (EEAnimal *)value;
    value = 0;
    if (result == keseOK) {
        result = file.Read(value);
        mPlayer = (EEPlayer *)value;
    }
    value = kNoUnit;
    if (result == keseOK) {
        result = file.Read(value);
        mLeader = (EEComplexUnit *)value;
    }
    value = kNoUnit;
    if (result == keseOK) {
        result = file.Read(value);
        mTarget = (EEComplexUnit *)value;
    }
    if (result == keseOK)
        result = mRange.Load(file);
    if (result == keseOK)
        result = file.Read(mUnknownf6);
    if (result == keseOK)
        result = file.Read(mUnknownb8);
    if (result == keseOK)
        result = file.Read(mHasYoung);
    if (result == keseOK)
        result = file.Read(mAnimal);
    if (result == keseOK)
        result = file.Read(mAreaID);
    if (result == keseOK)
        result = file.Read(mUnknownc4);
    if (result == keseOK)
        result = file.Read(mNextBirth);
    if (result == keseOK)
        result = file.Read(mUnknowne4);
    if (result == keseOK)
        result = file.Read(mUnknownd4);
    if (result == keseOK)
        result = file.Read(mUnknownd8);
    if (result == keseOK)
        result = file.Read(mReach);
    if (result == keseOK)
        result = file.Read(mMostUnits);
    if (result == keseOK)
        result = file.Read(mContinent);
    if (result == keseOK)
        result = file.Read(mNextHunt);
    if (result == keseOK)
        result = mTargetTile.Load(file);
    if (result == keseOK)
        result = mUnknown94.Load(file);
    count = 0;
    result = file.Read(count);
    if (result == keseOK) {
        mUnits.resize(count);
        for (U32 i = 0; i < count; i++) {
            value = 0;
            if (result == keseOK) {
                result = file.Read(value);
                mUnits[i] = (EEComplexUnit *)value;
            }
        }
    }
    if (result == keseOK)
        result = file.Read(mCirclingEnd);
    if (result == keseOK)
        result = file.Read(mLandingEnd);
    if (result == keseOK)
        result = file.Read(mUnknownc8);
    return result;
}

void EEHerd::FUN_0049e4e4()
{
    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        if (mUnits[i]->mUnknown200 == this)
            mUnits[i]->SetHerd(NULL);
        mUnits[i]->FUN_004fcad3();
    }
    mUnits.clear();
    mGraphics.clear();
}

void EEHerd::FUN_0049e542(U32 unitID)
{
    std::map<U32, EEGraphicObject *>::iterator graphic = mGraphics.find(unitID);

    if (graphic != mGraphics.end()) {
        (*graphic).second->FUN_004d343b();
        mGraphics.erase(graphic);
    }
}

bool EEHerd::FUN_0049e57f(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEComplexUnit *>::iterator at = std::find(mUnits.begin(), mUnits.end(), unit);
    bool result = at != mUnits.end();

    if (at != mUnits.end()) {
        mUnits.erase(at);
        unit->FUN_004fcad3();
        for (S32 i = mUnits.size() - 1; i >= 0; i--)
            tiles.push_back(U2DPoint<S32>(mUnits[i]->GetTileX(), mUnits[i]->GetTileY()));
        if (unit == mLeader) {
            if (mLeader != NULL)
                mLeader->FUN_004fcad3();
            mLeader = NULL;
        }
        if (unit->mUnknown200 == this)
            unit->SetHerd(NULL);
        FUN_0049e542(unit->mUnitID);
        if (!EEWorld::DAT_00918300.mUnknownb99 && tiles.empty())
            FUN_00411242(tiles);
    }
    return result;
}

S32 EEHerd::FUN_0049e6df(U32 major, U32 minor)
{
    std::vector<EEComplexUnit *> young;
    std::vector<U2DPoint<S32> > tiles;
    S32 i;

    mPlayer = EEWorld::DAT_00918300.GetPlayer((U32)mPlayer);
    mUnknowna4 = EEAnimal::DAT_008cfa38[(U32)mUnknowna4];
    if (mUnknowna4 != NULL)
        mReach = mUnknowna4->mField_cc * mUnknowna4->mField_cc;
    for (i = mUnits.size() - 1; i >= 0; i--) {
        if ((U32)mUnits[i] != kNoUnit) {
            U32 id = (U32)mUnits[i];

            mUnits[i] = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889(id));
            if (mUnits[i] != NULL) {
                mUnits[i]->Reference();
                mUnits[i]->SetHerd(this);
            }
        } else {
            mUnits[i] = NULL;
        }
        if (mUnits[i] == NULL)
            mUnits.erase(mUnits.begin() + i);
    }
    if (mUnits.size() > 0 && (mUnknowna4 == NULL || (*mUnits.begin())->mClass->mAnimal != mUnknowna4->mIndex))
        mUnknowna4 = EEAnimal::FUN_004a00a2((*mUnits.begin())->mClass->mAnimal);
    if ((U32)mLeader != kNoUnit) {
        mLeader = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)mLeader));
        if (mLeader != NULL)
            mLeader->Reference();
    } else {
        mLeader = NULL;
    }
    if (mUnknowna4 != NULL) {
        for (i = mUnits.size() - 1; i >= 0; i--) {
            FUN_0049ef73(mUnits[i]->mUpgrade->mGraphic, mUnits[i]->mUnitID);
            if (mUnits[i]->mUnknown343 && mUnknowna4->mGraphic != NULL)
                FUN_0049ef73(mUnknowna4->mGraphic, mUnits[i]->mUnitID);
        }
        if (mLeader == NULL && mUnknowna4->mField_84)
            FUN_0049d43e();
    }
    if ((U32)mTarget != kNoUnit) {
        mTarget = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)mTarget));
        if (mTarget != NULL)
            mTarget->Reference();
    } else {
        mTarget = NULL;
    }
    if (mUnits.size() > 0)
        mContinent = DAT_00917bc8.FUN_0041e111(*mUnits.begin());
    for (i = mUnits.size() - 1; i >= 0; i--)
        tiles.push_back(mUnits[i]->GetTilePoint());
    FUN_00411242(tiles);
    FUN_0049ddb9(young);
    mYoungCount = young.size();
    SPEND(22, mTiles.Size());
    return keseOK;
}

bool EEHerd::FUN_0049eb14(U32 time)
{
    EEComplexUnit *parent = FUN_0049da90();
    bool result = false;

    if (parent != NULL) {
        EEUnitClass *unitClass = mUnknowna4->FUN_004cfac7();
        EEUnit *made = unitClass->FUN_0061ed60(parent->GetTileX(), parent->GetTileY(), parent->GetPlayer()->GetPlayerNumber(),
                                                false, NULL);
        EEComplexUnit *young = dynamic_cast<EEComplexUnit *>(made);

        young->FUN_005f0133(mUnknowna4->GetField_c0());
        young->SetUnknown314(gPhysicsThread->mTime + kBeforeGrowing);
        young->SetUnknown2ac(unitClass->mField_1dc);
        parent->FUN_005e85f1(young);
        result = true;
    }
    mNextBirth = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_7c(), mUnknowna4->GetField_80()) + time;
    return result;
}

S32 EEHerd::FUN_0049ebf2(U32 major, U32 minor, FSFile &file)
{
    U32 count = 0;
    U32 value = mUnknowna4->mIndex;
    S32 result = file.Write(value);

    value = mPlayer->mPlayerNumber;
    if (result == keseOK)
        result = file.Write(value);
    U32 leader = mLeader == NULL ? kNoUnit : mLeader->mUnitID;
    value = leader;
    if (result == keseOK)
        result = file.Write(value);
    U32 target = mTarget == NULL ? kNoUnit : mTarget->mUnitID;
    value = target;
    if (result == keseOK)
        result = file.Write(value);
    if (result == keseOK)
        result = mRange.Save(file);
    if (result == keseOK)
        result = file.Write(mUnknownf6);
    if (result == keseOK)
        result = file.Write(mUnknownb8);
    if (result == keseOK)
        result = file.Write(mHasYoung);
    if (result == keseOK)
        result = file.Write(mAnimal);
    if (result == keseOK)
        result = file.Write(mAreaID);
    if (result == keseOK)
        result = file.Write(mUnknownc4);
    if (result == keseOK)
        result = file.Write(mNextBirth);
    if (result == keseOK)
        result = file.Write(mUnknowne4);
    if (result == keseOK)
        result = file.Write(mUnknownd4);
    if (result == keseOK)
        result = file.Write(mUnknownd8);
    if (result == keseOK)
        result = file.Write(mReach);
    if (result == keseOK)
        result = file.Write(mMostUnits);
    if (result == keseOK)
        result = file.Write(mContinent);
    if (result == keseOK)
        result = file.Write(mNextHunt);
    if (result == keseOK)
        result = mTargetTile.Save(file);
    if (result == keseOK)
        result = mUnknown94.Save(file);
    count = mUnits.size();
    result = file.Write(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            value = mUnits[i]->mUnitID;
            if (result == keseOK)
                result = file.Write(value);
        }
    }
    if (result == keseOK)
        result = file.Write(mCirclingEnd);
    if (result == keseOK)
        result = file.Write(mLandingEnd);
    if (result == keseOK)
        result = file.Write(mUnknownc8);
    return result;
}

void EEHerd::FUN_0049eea6(S32 count, bool isShuffled)
{
    std::vector<EEComplexUnit *> units(mUnits);

    if (isShuffled)
        FUN_004738af(units.begin(), units.end());
    if (count >= 0 && count < (S32)units.size())
        units.erase(units.begin() + count, units.end());
    for (S32 i = units.size() - 1; i >= 0; i--)
        units[i]->SetUnknown310(0);
}

void EEHerd::FUN_0049ef73(EEGraphicObject *graphic, U32 unitID)
{
    std::map<U32, EEGraphicObject *>::iterator its = mGraphics.find(unitID);

    if (its != mGraphics.end()) {
        if (graphic != (*its).second) {
            (*its).second->FUN_004d343b();
            (*its).second = graphic;
            graphic->FUN_004d29bc();
        }
    } else {
        graphic->FUN_004d29bc();
        mGraphics.insert(std::map<U32, EEGraphicObject *>::value_type(unitID, graphic));
    }
}

bool EEHerd::FUN_0049efdb(EEComplexUnit *unit)
{
    U2DPoint<S32> closest;
    U2DPoint<S32> tile = unit->GetTilePoint();
    bool result = false;

    if (unit->mPlayer == mPlayer && FUN_0049e237(unit) && mAnimal == unit->mClass->mAnimal && mUnits.size() < mMostUnits) {
        result = mTiles.Size() == 0;
        if (!result) {
            U16 continent = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());

            if (continent == mContinent || mContinent == 0) {
                result = mHull.FUN_0040dda4(tile);
                if (!result) {
                    closest = FUN_004113e2(tile);
                    result = closest.DistanceToSquared(tile) <= mReach;
                }
            }
        }
    }
    return result;
}

void EEHerd::FUN_0049f0c3(EEComplexUnit *prey)
{
    std::vector<EEComplexUnit *> units;
    std::vector<EEFormationSlot> slots;
    EEFInwardCircle *circle = dynamic_cast<EEFInwardCircle *>(EEFormation::FUN_004d7cfc(kFormationInwardCircle));
    GE3DPoint middle(0.0f, 0.0f, 0.0f);
    GE3DPoint place(0.0f, 0.0f, 0.0f);

    prey->FUN_00616b0c(middle);
    units = mUnits;
    circle->SetLocation(middle);
    circle->SetLeastRadius(gPhysicsThread->FUN_005531a8(1.25f, 2.75f));
    circle->FUN_004d7235(units, slots);
    while (units.size() > 0 && slots.size() != 0) {
        EEComplexUnit *closest = NULL;
        S32 index = 0;
        float least = -1.0f;

        for (S32 i = units.size() - 1; i >= 0; i--) {
            units[i]->FUN_00616b0c(place);
            KEPT distance = slots.back().mLocation.DistanceToSquared(place);

            if (least == -1.0f || distance < least) {
                closest = units[i];
                index = i;
                least = (float)distance;
            }
        }
        units.erase(units.begin() + index);
        EEUGLocation *goal = new EEUGLocation(slots.back().mLocation, true, false, true, slots.back().mFacing, false, 0);
        if (!FUN_0049de9d(closest, goal, false, kStatePrepareToMove) && goal != NULL)
            delete goal;
        slots.pop_back();
    }
    prey->Reference();
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = prey;
    mTargetTile = prey->GetTilePoint();
    circle->Dereference();
    SPEND(2, mTiles.Size());
}

U32 EEHerd::FUN_0049f333(U32 time)
{
    U2DPoint<S32> tile;
    bool result = true;

#ifdef PORT
    if (mTarget != NULL && mTarget->mHitPoints > 0 && (IsFixed(kFixBirdsStayOnShips) ? mLandingEnd > time : mLandingEnd <= time)) {
#else
    if (mTarget != NULL && mTarget->mHitPoints > 0 && mLandingEnd <= time) {
#endif
        tile = mTarget->GetTilePoint();
        if (tile.FUN_0041210d(mTargetTile) > kNearShip) {
            result = FUN_0049cc37();
            mTargetTile = tile;
        }
    } else {
        result = false;
    }
    if (!result) {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        FUN_0049eea6(mUnits.size(), true);
        mUnknownc4 = kHerdWanders;
        mLandingEnd = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_a0(), mUnknowna4->GetField_a4()) + time;
    }
    return kTick;
}

U32 EEHerd::FUN_0049f405(U32 time)
{
    U2DPoint<S32> tile;
    bool result = true;

    if (mTarget != NULL && mTarget->mHitPoints > 0 && mCirclingEnd > time) {
        tile.SetXY(mTarget->GetTileX(), mTarget->GetTileY());
        if (!mTargetTile.IsAt(tile)) {
            result = FUN_0049cfbb(tile, gPhysicsThread->FUN_005531c2(2, 5));
            mTargetTile = tile;
        }
    }
#ifdef PORT
    else
        result = false;
#endif
    if (!result) {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        FUN_0049eea6(mUnits.size(), true);
        mUnknownc4 = kHerdWanders;
        mCirclingEnd = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_a0(), mUnknowna4->GetField_a4()) + time;
    }
    return kTick;
}

U32 EEHerd::FUN_0049f4f3(U32 time)
{
    return kTick;
}

U32 EEHerd::FUN_0049f4fb(U32 time)
{
    if (mTarget != NULL && mTarget->mHitPoints > 0) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEUGAttackUnit *goal = NULL;

            if (mUnits[i]->mCurrentGoal == NULL) {
                goal = new EEUGAttackUnit(mUnits[i], mTarget, true);
                if (!FUN_0049de9d(mUnits[i], goal, false, kStateInitialAttackState) && goal != NULL)
                    delete goal;
            }
        }
    } else {
        FUN_0049eea6(gPhysicsThread->FUN_004605b6(mUnits), true);
        // the original's: it isn't after now, but at the start of the game
        mNextHunt = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_d0(), mUnknowna4->GetField_d4());
#ifdef PORT
        if (IsFixed(kFixHerdsRestAfterAHunt))
            mNextHunt += time;
#endif
        mUnknownc4 = kHerdWanders;
    }
    return kTick;
}

U32 EEHerd::FUN_0049f5ef(U32 time)
{
    if (mUnknownf9) {
        for (S32 i = mUnits.size() - 1; i >= 0; i--) {
            EEComplexUnit *unit = mUnits[i];
            U32 state = unit->GetState();

            if (!unit->mUnknown33b && unit->mTileX != kOffTheMap && (state == kStateIdle || state == kStateCircle)
                && mUnknownc4 == kHerdWanders && unit->mUpgrade->mUnknown160 && unit->mUnknown310 < time
                && unit->mUnknown1e4 == NULL)
                FUN_0049d5f7(unit, time);
        }
        if (mHasYoung && mUnits.size() < mMostUnits && mNextBirth < time)
            FUN_0049eb14(time);
        if (mUnknownc4 == kHerdWanders && mUnknowna4->mIndex == kAnimalFollowingShips && mLandingEnd <= time) {
            if (gPhysicsThread->mRandom.Generate() <= 0.45f && FUN_0049cc37() && mTarget != NULL) {
                mTargetTile = mTarget->GetTilePoint();
                mUnknownc4 = kHerdFollowsShips;
            }
            mLandingEnd = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_a0(), mUnknowna4->GetField_a4()) + time;
        }
        if (mUnknownc4 == kHerdWanders && mUnknowna4->mIndex == kAnimalCirclingShips && mCirclingEnd <= time) {
            if (gPhysicsThread->mRandom.Generate() <= 0.45f && FUN_0049d216() && mTarget != NULL) {
                mTargetTile = mTarget->GetTilePoint();
                mUnknownc4 = kHerdCirclesShips;
            }
            mCirclingEnd = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_a0(), mUnknowna4->GetField_a4()) + time;
        }
        if (mUnknowna4->mField_b9 && mNextHunt <= time) {
            if (FUN_0049e022())
                mUnknownc4 = kHerdStalks;
            mNextHunt = gPhysicsThread->FUN_005531c2(mUnknowna4->GetField_dc(), mUnknowna4->GetField_e0()) + time;
        }
    }
    SPEND(2, mTiles.Size());
    return kTick;
}

U32 EEHerd::FUN_0049f83d(U32 time)
{
    U2DRectangle<S32> area;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 goneCount = 0;

    for (S32 i = mUnits.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = mUnits[i];
        bool isGoing = false;

        if (map->FUN_004039ac(UMFloor(unit->GetX()), UMFloor(unit->GetY())) != NULL) {
            for (S32 j = unit->GetGoalQueue(0).mGoals.size() - 1; j >= 0 && !isGoing; j--) {
                EEUGLocation *goal = dynamic_cast<EEUGLocation *>(unit->GetGoalQueue(0).mGoals[j]);

                if (goal != NULL)
                    isGoing = map->FUN_004039ac(UMFloor(goal->mLocation.GetX()), UMFloor(goal->mLocation.GetY())) == NULL;
            }
            if (!isGoing) {
                U2DPoint<S32> place;
                EEAIArea *outside = DAT_00917bc8.FUN_00426168(kContinentOutside, gPhysicsThread->mRandom);

                if (outside != NULL) {
                    U2DPoint<S32> tile = outside->FUN_004115b4();

                    area.SetLeft(tile.GetX());
                    area.SetRight(tile.GetX());
                    area.SetTop(tile.GetY());
                    area.SetBottom(tile.GetY());
                    area.FUN_0041da0d(10, false);
                    if (map->FUN_004039ac(area.GetTopLeft()) == NULL)
                        place = area.GetTopLeft();
                    else if (map->FUN_004039ac(area.GetTopRight()) == NULL)
                        place = area.GetTopRight();
                    else if (map->FUN_004039ac(area.GetBottomRight()) == NULL)
                        place = area.GetBottomRight();
                    else if (map->FUN_004039ac(area.GetBottomLeft()) == NULL)
                        place = area.GetBottomLeft();
                    else
                        place.SetXY(kOffTheMap, kOffTheMap);
                } else {
                    place.SetXY(kOffTheMap, kOffTheMap);
                }
                EEUGLocation *goal = new EEUGLocation(place.GetX() + 0.5f, place.GetY() + 0.5f, 0.0f, true, true, false,
                                                      0.0f, false, 0);
                if (!FUN_0049de9d(unit, goal, false, kStatePrepareToMove) && goal != NULL)
                    delete goal;
            }
        } else {
            goneCount++;
        }
    }
    if (goneCount == mUnits.size())
        mUnknownc4 = kHerdIsGone;
    return kTick;
}

U32 EEHerd::FUN_0049fc11(U32 time)
{
    if (mTarget != NULL && mTarget->mHitPoints > 0) {
        if (!mTargetTile.IsAt(mTarget->GetTilePoint()))
            FUN_0049f0c3(mTarget);
        if (mNextHunt <= time) {
            FUN_0049cb32(mTarget, mUnits);
            mUnknownc4 = kHerdHunts;
        }
    } else {
        if (mTarget != NULL)
            mTarget->FUN_004fcad3();
        mTarget = NULL;
        FUN_0049eea6(mUnits.size(), true);
        mUnknownc4 = kHerdWanders;
    }
    return kHuntTick;
}

bool EEHerd::FUN_004a00b0(EEComplexUnit *unit)
{
    return std::find(mUnits.begin(), mUnits.end(), unit) != mUnits.end();
}
