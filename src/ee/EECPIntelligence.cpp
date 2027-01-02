#define U2DPOINT_INLINE
#include "EECPIntelligence.h"

#include "../common/Spend.h"
#include "../lle/UFloat.h"
#include "DeleteAll.h"
#include "EEAIFOBestRegionToAttack.h"
#include "EEAIContinentManager.h"
#include "EECPIArmy.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEInfluenceTable.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EETeam.h"
#include "EETown.h"
#include "EEUGGather.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "UnitFamilies.h"
#include "../common/Fixes.h"

#include <algorithm>


void FUN_00633338(S32 x, S32 y, S32 distance, std::vector<U2DPoint<S32> > &tiles);

const U32 kFilePause = 30000;           // ms before a player's units are counted again
const U32 kWonderSeconds = 34;          // the row of dbworld: how long wonders have to stand
const S32 kPlaceRegions = 2;            // how many regions around a place count for its strength

typedef std::pair<EEComplexUnit *, S32> Place_0047d258;     // a unit, and how strong its player is there

// the most first
struct FamilyCountSorter {
    bool operator()(const EECPIntelligencePlayerFile::FamilyCount &a,
                    const EECPIntelligencePlayerFile::FamilyCount &b) const { return a.mCount > b.mCount; }
};

// (our name) the region of a tile
inline U2DPoint<S32> RegionOf(const U2DPoint<S32> &tile)
{
    return U2DPoint<S32>(tile.GetX() / EEWorld::DAT_00918300.mInfluence->mTilesPerRegion, tile.GetY() / EEWorld::DAT_00918300.mInfluence->mTilesPerRegion);
}

// by its unit's region of the influence table
struct PlaceRegionSorter {
    bool operator()(const Place_0047d258 &a, const Place_0047d258 &b) const
    {
        U2DPoint<S32> x = RegionOf(U2DPoint<S32>(a.first->mTileX, a.first->mTileY));
        U2DPoint<S32> y = RegionOf(U2DPoint<S32>(b.first->mTileX, b.first->mTileY));
        return x < y;
    }
};

struct PlaceRegionEqual {
    bool operator()(const Place_0047d258 &a, const Place_0047d258 &b) const
    {
        U2DPoint<S32> x = RegionOf(U2DPoint<S32>(a.first->mTileX, a.first->mTileY));
        U2DPoint<S32> y = RegionOf(U2DPoint<S32>(b.first->mTileX, b.first->mTileY));
        return x == y;
    }
};

struct ResourceSorter_0047e4d1 {
    bool operator()(EEUnit *a, EEUnit *b) const { return a->mUnitID < b->mUnitID; }
};

EECPIntelligencePlayerFile::EECPIntelligencePlayerFile(EEComputerPlayer *computer, EEPlayer *player)
{
    mComputer = computer;
    mPlayer = player;
    mUnknown60 = 0;
    mUnknown68 = 0;
    mUnknown64 = 0;
    mNextUpdate = 0;
    FUN_0047d06b();
}

void EECPIntelligencePlayerFile::FUN_0047c94a(EEComplexUnit *unit)
{
    std::vector<EECPIArmy *> armies;
    EECPIArmy *army;
    S32 i;

    if ((unit->mClass->mTerrain & kUnitOnLand) != 0 && !unit->mClass->GetIsCitizen() && unit->mClass->mAttack != 0
        && unit->mClass->mSpeed != 0.0f) {
        for (i = mArmies.size() - 1; i >= 0; i--)
            if (mArmies.begin()[i]->FUN_0047bee9(unit))
                armies.push_back(mArmies.begin()[i]);
        if (armies.size() == 0) {
            army = new EECPIArmy;
            army->FUN_0047bdf0(unit);
            mArmies.push_back(army);
        } else if (armies.size() == 1) {
            army = *armies.begin();
            army->FUN_0047bdf0(unit);
        } else {
            EECPIArmy *largest = armies.back();
            S32 most = largest->mPower;

            // ee's mistake: the number of tiles against a power (docs/BUGS.md)
            for (i = armies.size() - 2; i >= 0; i--)
#ifdef PORT
                if ((IsFixed(kFixArmiesAreComparedByPower) ? armies[i]->mPower : (S32)armies[i]->mTiles.Size()) > most) {
#else
                if (armies.begin()[i]->mTiles.Size() > most) {
#endif
                    largest = armies[i];
                    most = largest->mPower;
                }
            for (i = armies.size() - 1; i >= 0; i--)
                if (armies[i] != largest) {
                    largest->FUN_0047be74(armies[i]);

                    std::vector<EECPIArmy *>::iterator at = std::find(mArmies.begin(), mArmies.end(), armies[i]);

                    if (at != mArmies.end()) {
                        army = *at;
                        mArmies.erase(at);
                        delete army;
                    }
                    armies[i] = NULL;
                }
            largest->FUN_0047bdf0(unit);
        }
    }
}

void EECPIntelligencePlayerFile::FUN_0047cbcc(EEComputerPlayer *computer, bool isNow, bool withArmies)
{
    std::vector<EEUnit *> resources;
    U2DPoint<S32> tile;
    EEUnit *resource;
    std::vector<EEUnit *>::iterator end;
    S32 i;
    U32 time;

    if (isNow || gPhysicsThread->mTime > mNextUpdate) {
        FUN_0047d06b();
        mHitPoints = 0;

        EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;

        if (unit != NULL) {
            mBounds.SetLeft(unit->mTileX);
            mBounds.SetRight(unit->mTileX);
            mBounds.SetTop(unit->mTileY);
            mBounds.SetBottom(unit->mTileY);
        }
        while (unit != NULL) {
            EEUnit *next = (EEUnit *)unit->mNext;

#ifdef PORT
            if (unit->mHitPoints > 0 && computer->Knows(unit)) {
#else
            if (unit->mHitPoints > 0) {
#endif
                FUN_0047d7ed(unit);
                mHitPoints += (S32)unit->mUpgrade->mAttack;

                EEComplexUnit *complex = unit->mComplexUnit;

                if (complex != NULL) {
                    if (withArmies)
                        FUN_0047c94a(complex);
                    if (complex->mUnknown1d8 == NULL) {
                        if (unit->mTileX != kOffTheMap)
                            tile.SetXY(unit->mTileX, unit->mTileY);
                        else
                            tile.SetXY(URoundDownS32(unit->mComplexUnit->mUnknown124.GetX()),
                                       URoundDownS32(unit->mComplexUnit->mUnknown124.GetY()));
                    } else {
                        if (unit->mComplexUnit->mUnknown1d8->mTileX != kOffTheMap)
                            tile.SetXY(unit->mComplexUnit->mUnknown1d8->mTileX,
                                       unit->mComplexUnit->mUnknown1d8->mTileY);
                        else
                            tile.SetXY(URoundDownS32(unit->mComplexUnit->mUnknown1d8->mUnknown124.GetX()),
                                       URoundDownS32(unit->mComplexUnit->mUnknown1d8->mUnknown124.GetY()));
                    }
                    mBounds.Extend(tile);
                    if (unit->mClass->mClassType == kClassLandCitizen && complex->mCurrentGoal != NULL
                        && complex->mCurrentGoal->mKind == kGoalGather) {
                        resource = dynamic_cast<EEUGGather *>(complex->mCurrentGoal)->mResourceTarget;
                        if (resource != NULL)
                            resources.push_back(resource);
                    }
                }
            }
            unit = next;
        }
        std::sort(mFamilies.begin(), mFamilies.end(), FamilyCountSorter());
        std::sort(mClasses.begin(), mClasses.end(), EEAIFOIntelligenceAIFamilyAndUnitTypeSorter(this));
        mUnknown80 = 0;
        for (U32 j = 0; j < EEWorld::DAT_00918300.FUN_0044131b(); j++) {
            U32 number = mPlayer->mPlayerNumber;

            if (EEWorld::DAT_00918300.mTeams[j].FUN_004413d0(number)) {
                EEVCWonder *wonders = EEWorld::DAT_00918300.mTeams[j].mVictoryCondition;
                SPEND(8, resources.size());

                if (wonders != NULL && wonders->FUN_0052c3f9(time) != NULL) {
                    // ee's mistake: this is what is left of the time, not what has gone by (docs/BUGS.md)
                    S32 percent = (S32)((KEPT)time / DAT_00917bb0.GetField_10(kWonderSeconds) * 100.0f);

#ifdef PORT
                    // what has gone by, so that the one who is nearest to it has the most
                    if (IsFixed(kFixTheNearestVictoryIsStopped))
                        percent = percent < 100 ? 100 - percent : 1;
#endif
                    if (percent > mUnknown80)
                        mUnknown80 = percent;
                }
            }
        }
        // those that several gather at count once
        std::sort(resources.begin(), resources.end(), ResourceSorter_0047e4d1());

        end = std::unique(resources.begin(), resources.end());

        resources.erase(end, resources.end());
        for (i = resources.size() - 1; i >= 0; i--)
            mGatherers[resources.begin()[i]->mResource]++;
        KEPT soldier = computer->mUnknownc64;
        KEPT citizen = computer->mUnknownc60;

#ifdef PORT
        mStrength = (mLandCount + mAircraftCount + mShipCount + mSpaceCount) * soldier + mCitizenCount * citizen;
#else
        mStrength = (mLandCount + mAircraftCount + mShipCount) * soldier + mCitizenCount * citizen;
#endif
        mNextUpdate = gPhysicsThread->mTime + kFilePause;
        for (i = mArmies.size() - 1; i >= 0; i--)
            mArmies[i]->EEAIArea::FUN_0041166f();
    }
}

U32 EECPIntelligencePlayerFile::FUN_0047d060() { return DeleteAll(mArmies); }

void EECPIntelligencePlayerFile::FUN_0047d06b()
{
    mFamilies.clear();
    mAirPower = 0;
    mAircraftCount = 0;
    mBounds.Clear();
    mStrength = 0.0f;
    mLandPower = 0;
    mLandCount = 0;
    mBuildingCount = 0;
    mUnknown84 = 0;
    mHitPoints = 0;
    mNavalPower = 0;
    mShipCount = 0;
#ifdef PORT
    mSpacePower = 0;
    mSpaceCount = 0;
#endif
    mUnknowna8 = 0;
    mClasses.clear();
    mCitizenCount = 0;
    mUnknown80 = 0;
    FUN_0047d060();
    for (S32 i = 0; i < 7; i++)
        mGatherers[i] = 0;
}

KEPT EECPIntelligencePlayerFile::FUN_0047d0d9(float value) { return value * 2.5f; }

S32 EECPIntelligencePlayerFile::FUN_0047d0e6(S32 family) const
{
    S32 result = 0;

    for (S32 i = mFamilies.size() - 1; i >= 0; i--)
        if (mFamilies[i].mFamily == family) {
            result = mFamilies[i].mCount;
            break;
        }
    return result;
}

#ifdef PORT
void EECPIntelligencePlayerFile::FUN_0047d11c(std::vector<EEComplexUnit *> &units, U16 continent, bool isInSpace)
#else
void EECPIntelligencePlayerFile::FUN_0047d11c(std::vector<EEComplexUnit *> &units, U16 continent)
#endif
{
    EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnit *next;

    units.clear();
    while (unit != NULL) {
        next = (EEUnit *)unit->mNext;
#ifdef PORT
        if (!mComputer->Knows(unit)) {
            unit = next;
            continue;
        }
#endif
#ifdef PORT
        if (unit->mComplexUnit != NULL && unit->mHitPoints > 0
            && unit->mClass->mCanEnter[isInSpace ? kTerrainSpace : 1]) {
#else
        if (unit->mComplexUnit != NULL && unit->mHitPoints > 0 && unit->mClass->mCanEnter[1]) {
#endif
            U32 x = unit->mTileX;
            U32 y = unit->mTileY;

            if (map->GetTile(x, y) != NULL && (continent == 0 || continent == DAT_00917bc8.FUN_00412f4c(x, y))) {
                EEComplexUnit *complex = unit->mComplexUnit;

                units.push_back(complex);
            }
        }
        unit = next;
    }
}

void EECPIntelligencePlayerFile::FUN_0047d1c0(U16 continent, std::vector<EEComplexUnit *> &units)
{
    EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnit *next;

    units.clear();
    while (unit != NULL) {
        next = (EEUnit *)unit->mNext;
#ifdef PORT
        if (!mComputer->Knows(unit)) {
            unit = next;
            continue;
        }
#endif
        if (unit->mComplexUnit != NULL && unit->mHitPoints > 0) {
            U32 x = unit->mTileX;
            U32 y = unit->mTileY;

            if (map->GetTile(x, y) != NULL && (continent == 0 || continent == DAT_00917bc8.FUN_00412f4c(x, y))) {
                EEComplexUnit *complex = unit->mComplexUnit;

                units.push_back(complex);
            }
        }
        unit = next;
    }
}

void EECPIntelligencePlayerFile::FUN_0047d258(std::vector<EECPILocation> &places, S32)
{
    std::vector<EEComplexUnit *> units;
    std::vector<Place_0047d258> found;
    std::vector<EECPILocation> unused;
    EECPILocation place;
    EEUnit *unit = (EEUnit *)mPlayer->mFirstUnit;
    EETown *theirs = mPlayer->FUN_0047e5be(TownWorthMore());
    EETown *ours = mComputer->FUN_0047e5be(TownWorthMore());
    std::vector<Place_0047d258>::iterator end;
    S32 i;
    bool isElsewhere = theirs != NULL && ours != NULL && theirs->mArea != ours->mArea;

    while (unit != NULL) {
        EEUnit *next = (EEUnit *)unit->mNext;

#ifdef PORT
        if (!mComputer->Knows(unit)) {
            unit = next;
            continue;
        }
#endif
        if (unit->mComplexUnit != NULL && unit->mTileX != kOffTheMap) {
            if (unit->mClass->Slot54())
{
                EEComplexUnit *building = unit->mComplexUnit;
                found.push_back(std::make_pair(building, 0));
            }
            if (found.size() == 0) {
                EEComplexUnit *any = unit->mComplexUnit;
                units.push_back(any);
            }
        }
        unit = next;
    }
    if (found.size() == 0)
        for (i = units.size() - 1; i >= 0; i--)
            found.push_back(std::make_pair(units[i], 0));
    std::sort(found.begin(), found.end(), PlaceRegionSorter());

    end = std::unique(found.begin(), found.end(), PlaceRegionEqual());

    if (end != found.end())
        found.erase(end, found.end());
    if (found.size() > 0) {
        for (i = found.size() - 1; i >= 0; i--) {
            S32 power = FUN_0047d5c4(found[i].first->GetTileX(), found[i].first->GetTileY(), kPlaceRegions);

            if (isElsewhere) {
                EEComplexUnit *at = found[i].first;

                if (DAT_00917bc8.FUN_00412f4c(at->GetTileX(), at->mTileY) == ours->mArea && theirs->mUnknown78 > 0)
                    power += theirs->mUnknown78;
            }
            found[i].second = power;
        }
        std::sort(found.begin(), found.end(), Class_0042dc21());
        for (i = 0; i < (S32)found.size(); i++) {
            place.FUN_0047c859(found[i].first);
            places.push_back(place);
        }
    }
}

S32 EECPIntelligencePlayerFile::FUN_0047d5c4(S32 x, S32 y, S32 distance)
{
    std::vector<U2DPoint<S32> > regions;
    EEInfluenceTable *table = EEWorld::DAT_00918300.mInfluence;
    U32 player = mPlayer->mPlayerNumber;
    S32 result = 0;

    S32 regionX = x / table->mTilesPerRegion;
    S32 regionY = y / table->mTilesPerRegion;

    FUN_00633338(regionX, regionY, distance, regions);
    regions.push_back(U2DPoint<S32>(regionX, regionY));
    for (S32 i = regions.size() - 1; i >= 0; i--)
        result += table->FUN_0048082c(player, regions[i].GetX(), regions[i].GetY());
    return result;
}

void EECPIntelligencePlayerFile::FUN_0047d675(EEUnit *unit)
{
    S32 family = unit->mClass->mField_224;
    FamilyCount count;

    for (S32 i = mFamilies.size() - 1; i >= 0; i--)
        if (mFamilies[i].mFamily == family) {
            mFamilies[i].mCount++;
            return;
        }
    count.mFamily = family;
    count.mCount = 1;
    mFamilies.push_back(count);
}

void EECPIntelligencePlayerFile::FUN_0047d6d9(EEUnit *unit)
{
    EEUnitClass *unitClass = unit->mClass;
    S32 family = unitClass->mField_224;
    U32 index = unitClass->mIndex;
    ClassCount count;
    SPEND(16, mClasses.size());

    for (S32 i = mClasses.size() - 1; i >= 0; i--)
        if (mClasses[i].mUnitClass == index) {
            mClasses[i].mCount++;
            goto counted;
        }
    {
        count.mUnitClass = index;
        count.mFamily = family;
        count.mCount = 1;
        mClasses.push_back(count);
    }
counted:
    if (!unitClass->GetIsCitizen()
        && (unitClass->mAttack > 0 || unitClass->mUnknown61f || unitClass->mIsInSet81
            || unitClass->mConversionPercent != 0.0f)) {
        if ((unitClass->mTerrain & kUnitInAir) != 0) {
            mAirPower += unitClass->mField_370;
            mAircraftCount++;
        } else if ((unitClass->mTerrain & kUnitOnWater) != 0) {
            mNavalPower += unitClass->mField_370;
            mShipCount++;
#ifdef PORT
        } else if ((unitClass->mTerrain & kUnitInSpace) != 0) {
            mSpacePower += unitClass->mField_370;
            mSpaceCount++;
#endif
        } else {
            mLandPower += unitClass->mField_370;
            mLandCount++;
        }
    }
}

void EECPIntelligencePlayerFile::FUN_0047d7ed(EEUnit *unit)
{
    U32 family = unit->mClass->mFamily;

    FUN_0047d675(unit);
    if (unit->mClass->GetIsCitizen()) {
        mCitizenCount++;
    } else {
        switch (family) {
        case 3:
            if (!unit->mClass->mIsInSet9)
                mBuildingCount++;
            break;
        case 2:
        case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        case 19: case 20: case 21:
        case 23:
        case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 33: case 34:
        case 36: case 37: case 38: case 39: case 40: case 41: case 42: case 43: case 44: case 45: case 46: case 47:
        case 48: case 49: case 50:
        case 52: case 53: case 54: case 55: case 56:
            FUN_0047d6d9(unit);
            break;
        }
    }
}

EECPIntelligence::EECPIntelligence(EEComputerPlayer *player)
{
    mPlayer = player;
}

EECPIntelligence::~EECPIntelligence()
{
    std::map<U32, EECPIntelligencePlayerFile *>::iterator at;

    for (at = mFiles.begin(); at != mFiles.end(); ++at)
        delete (*at).second;
}

EECPIntelligencePlayerFile *EECPIntelligence::FUN_0047d90b(EEComputerPlayer *computer, EEPlayer *player)
{
    std::map<U32, EECPIntelligencePlayerFile *>::iterator at = mFiles.find(player->GetPlayerNumber());
    EECPIntelligencePlayerFile *file = at != mFiles.end() ? (*at).second : NULL;

    if (file == NULL) {
        file = new EECPIntelligencePlayerFile(computer, player);
        mFiles.insert(std::map<U32, EECPIntelligencePlayerFile *>::value_type(player->GetPlayerNumber(), file));
    }
    file->FUN_0047cbcc(computer, false, false);
    return file;
}

EEPlayer *EECPIntelligence::FUN_0047d99a(EEPlayer *player)
{
    std::vector<EEPlayer *> enemies;
    EEPlayer *result = NULL;

    for (U32 i = 1; i < EEWorld::DAT_00918300.mPlayerCount; i++) {
        result = EEWorld::DAT_00918300.GetPlayer(i);
        if (result != player && player->mIsEnemy[result->mPlayerNumber])
            enemies.push_back(result);
        result = NULL;
    }
    if (enemies.size() > 0)
        result = enemies[gPhysicsThread->FUN_004605b6(enemies)];
    if (result == NULL)
        result = EEWorld::DAT_00918300.GetPlayer(0);
    return result;
}

bool EEAIFOIntelligenceAIFamilyAndUnitTypeSorter::operator()(const EECPIntelligencePlayerFile::ClassCount &a,
                                                             const EECPIntelligencePlayerFile::ClassCount &b) const
{
    const std::vector<EECPIntelligencePlayerFile::FamilyCount> &families = mFile->mFamilies;
    bool result = false;
    U32 count = families.size();

    if (a.mFamily != b.mFamily) {
        for (U32 i = 0; i < count; i++) {
            if (a.mFamily == families[i].mFamily) {
                result = false;
                break;
            }
            if (b.mFamily == families[i].mFamily) {
                result = true;
                break;
            }
        }
    } else {
        result = b.mCount > a.mCount;
    }
    return result;
}

EECPIntelligencePlayerFile::~EECPIntelligencePlayerFile()
{
    FUN_0047d060();
}
