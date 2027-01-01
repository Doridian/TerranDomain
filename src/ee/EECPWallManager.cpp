// This file has the points' constructor in line.
#define U2DPOINT_INLINE

#include "EECPWallManager.h"

#include "../common/Spend.h"
#include "../lle/FSFile.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIForest.h"
#include "EEAIGraphPathGoalModifiers.h"
#include "EEAIPathArea.h"
#include "EEAIPathGoalModifiers.h"
#include "EEAIPathSubSector.h"
#include "EEArtificialIntelligence.h"
#include "EEAutoPathRequest.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPUnitManager.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEMessages.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EEUCGate.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EECPResourceCenter.h"
#include "RTSTile.h"
#include "TileTests.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"

#include <algorithm>

// never used
const UString EECPWallManager::DAT_008cf6c8("EECPWallManager-Data");

const U32 kAttempts = 9;

// (our name) one after the other, until there's a line for the wall
struct WallAttempt {
    float mFrom;            // the part of the way that is looked at, 0 to 1, from the town on
    float mTo;
    S32 mLength;            // how long the lines across it are that are tried
};

WallAttempt DAT_008cf6d8[kAttempts];

// These were compiled without optimisation.
#pragma optimize("", off)

// (our name) the enemies first whose town is farthest
struct FarthestEnemySorter {
    FarthestEnemySorter(EECPWallManager *manager, EEComplexUnit *town) : mManager(manager), mTown(town) {}
    bool operator()(EEPlayer *a, EEPlayer *b)       // ee:00497456
    {
        EEUnit *place = mManager->FUN_004983f5(a);
        EEUnit *otherPlace = mManager->FUN_004983f5(b);
        float distance = mTown->FUN_00406d5e((EEComplexUnit *)place);
        float thatDistance = mTown->FUN_00406d5e((EEComplexUnit *)otherPlace);
        bool result = distance > thatDistance;

        return result;
    }

    EECPWallManager *mManager;
    EEComplexUnit *mTown;
};

// (our name) the lines nearest to a town first, by their middles; of two about as far the shorter one
struct TownLineSorter {
    TownLineSorter(EEComplexUnit *town, float alike) : mTown(town), mAlike(alike) {}
    bool operator()(const WallLine &a, const WallLine &b)       // ee:004974c6
    {
        std::vector<U2DPoint<S32> > span;
        U2DPoint<S32> halfway;
        U2DPoint<S32> secondMiddle;
        S32 distanceA;
        S32 distanceB;
        S32 difference;
        U32 itsCount;
        U32 otherCount;
        bool result;

        FUN_0063580c(a.mFrom, a.mTo, span);
        itsCount = span.size();
        halfway = span[itsCount / 2];
        distanceA = mTown->GetTilePoint().DistanceToSquared(halfway);
        FUN_0063580c(b.mFrom, b.mTo, span);
        otherCount = span.size();
        secondMiddle = span[otherCount / 2];
        distanceB = mTown->GetTilePoint().DistanceToSquared(secondMiddle);
        difference = distanceB - distanceA;
        if ((KEPT)(difference < 0 ? -difference : difference) < mAlike)
            result = itsCount < otherCount;
        else
            result = distanceA < distanceB;
        return result;
    }

    EEComplexUnit *mTown;
    float mAlike;
};

// (our name) the lines nearest to a tile first, by their middles
struct TileLineSorter {
    TileLineSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    bool operator()(const WallLine &a, const WallLine &b)       // ee:004976b8
    {
        std::vector<U2DPoint<S32> > span;
        U2DPoint<S32> halfway;
        U2DPoint<S32> secondMiddle;
        S32 distanceA;
        S32 distanceB;

        FUN_0063580c(a.mFrom, a.mTo, span);
        halfway = span[span.size() / 2];
        distanceA = mFrom.DistanceToSquared(halfway);
        FUN_0063580c(b.mFrom, b.mTo, span);
        secondMiddle = span[span.size() / 2];
        distanceB = mFrom.DistanceToSquared(secondMiddle);
        return distanceA < distanceB;
    }

    U2DPoint<S32> mFrom;
};

#pragma optimize("", on)

// (our name)
struct IsTown {
    IsTown(EEComplexUnit *town) : mTown(town) {}
    bool operator()(const WallTown &town) const { return town.first == mTown; }

    EEComplexUnit *mTown;
};

// (our name)
struct IsSameLine {
    IsSameLine(const U2DPoint<S32> &from, const U2DPoint<S32> &to) : mFrom(from), mTo(to) {}
    bool operator()(const WallLine &line) const { return mFrom.IsAt(line.mFrom) && mTo.IsAt(line.mTo); }      // ee:0049abcd

    U2DPoint<S32> mFrom;
    U2DPoint<S32> mTo;
};

inline bool IsSomewhere(const U2DPoint<S32> &tile)          // (our name)
{
    return tile.GetX() != 0 || tile.GetY() != 0;
}

EECPWallManager::EECPWallManager(EECPCivilizationManager *civilization)
{
    mCivilization = civilization;
    mPlayer = civilization->mPlayer;
    mNextTime = 0;
    mRequest = NULL;
    mTown = NULL;
    mEnemysTown = NULL;
    mIsPlanning = false;
    mGate.SetXY(0, 0);
    mUnknown70 = 0.0f;
    mIsAwaited = false;
    mUnknown7c = 0;
    mUnknown74 = 0.0f;
    mAttempt = 0;
}

EECPWallManager::~EECPWallManager()
{
    FUN_00497f51();
}

bool EECPWallManager::FUN_004978ee(const std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > around;
    std::vector<U2DPoint<S32> > ring;
    std::vector<EEUnit *> units;
    std::vector<U2DPoint<S32> >::iterator last;
    U2DPoint<S32> tile;
    bool result = false;

    std::vector<U2DPoint<S32> >::const_iterator i = tiles.begin();
    while (true) {
        if (i == tiles.end())
            break;
        around.push_back(*i);
        for (U32 distance = 1; distance <= 2; distance++) {
            FUN_00633338((*i).GetX(), (*i).GetY(), distance, ring);
            around.insert(around.end(), ring.begin(), ring.end());
        }
        ++i;
    }
    std::sort(around.begin(), around.end());
    last = std::unique(around.begin(), around.end());
    around.erase(last, around.end());
    FUN_0063646b(around, units);
    std::vector<EEUnit *>::iterator j = units.begin();
    while (true) {
        if (j == units.end() || result)
            break;
        result = (*j)->mClass->Slot54();
        if (result && (*j)->mPlayer == mPlayer && (*j)->mClass->mIsInSet9 && (*j)->mClass->mClassType != kClassGate) {
            tile.SetXY((*j)->mTileX, (*j)->mTileY);
            if (std::find(tiles.begin(), tiles.end(), tile) != tiles.end())
                result = false;
        }
        ++j;
    }
    return result;
}

void EECPWallManager::FUN_00497b0a(EEComplexUnit *town)
{
    std::vector<EEPlayer *> enemies;
    EEPlayer *player;

    for (std::vector<WallTown>::iterator i = mTowns.begin(); i != mTowns.end();) {
        if ((*i).first == town) {
            (*i).first->FUN_004fcad3();
            i = mTowns.erase(i);
        } else
            ++i;
    }
    for (U32 number = 1; number < EEWorld::DAT_00918300.mPlayerCount; number++) {
        player = EEWorld::DAT_00918300.GetPlayer(number);
        if (player != NULL && mPlayer->IsEnemy(player) && FUN_004983f5(player) != NULL)
            enemies.push_back(player);
    }
    if (enemies.size() > 0) {
        std::sort(enemies.begin(), enemies.end(), FarthestEnemySorter(this, town));
        std::vector<EEPlayer *>::iterator i = enemies.begin();
        while (true) {
            if (i == enemies.end())
                break;
            town->Reference();
            mTowns.push_back(WallTown(town, *i));
            ++i;
        }
    }
    mNextTime = gPhysicsThread->mTime + 30000;
}

void EECPWallManager::FUN_00497c3f(const U2DPoint<S32> &from, const U2DPoint<S32> &to, U32 unitClass, bool isAwaited)
{
    GE2DPoint start((KEPT)from.GetX(), (KEPT)from.GetY());
    GE2DPoint end((KEPT)to.GetX(), (KEPT)to.GetY());
    S32 technology = EEUnitClass::GetTechOf(unitClass);
    U32 builders = UMCeilUnsigned(start.DistanceTo(end) * 0.1f);

    builders = builders > 1 ? builders : 1;
    for (U32 i = 0; i < builders; i++) {
        EECPUnitManager *manager = mCivilization->mUnits;
        EEComplexUnit *citizen = manager->FUN_0048f463((U2DPoint<float> &)start, unitClass);

        if (citizen != NULL) {
            mPlayer->FUN_00554e85(citizen, false);
            citizen->FUN_005e9664(0);
            citizen->FUN_005efcf0(5000);
            citizen->mClass->FUN_0061ad41(citizen);
            citizen->SetUnknown341(true);
        }
    }
    U32 j = 0;
    while (true) {
        if (j >= mPlayer->mSelection->FUN_0055d82a())
            break;
        mPlayer->mSelection->FUN_0055d81b(j)->SetUnknown341(false);
        j++;
    }
    if (mPlayer->mSelection->FUN_0055d82a() > 0) {
        mIsAwaited = isAwaited;
        EEMBuildWall *message = new EEMBuildWall(start, end, technology, mPlayer->GetPlayerNumber());
        message->Execute();
        message->Dereference();
        mPlayer->FUN_0055c618();
        mPlayer->FUN_0055f8bb(false, true);
        EEWorld::DAT_00918300.FUN_0053b8ac();
        mIsAwaited = false;
    }
}

bool EECPWallManager::FUN_00497dc7(const U2DPoint<S32> &from, const U2DPoint<S32> &to, bool isNearAreas, bool isAnywhere)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> middle;
    KEPT distance = mPlayer->mDropOffDistance * 0.75f;
    S32 least = URound(distance * distance);
    bool result = true;

    FUN_0063580c(from, to, tiles);
    if (!isNearAreas) {
        for (U32 i = 0, count = tiles.size(); i < count && result; i++) {
            for (U32 j = 0; j < mPlayer->FUN_0046bf56() && result; j++) {
                mPlayer->FUN_0043142d(j)->FUN_0048844c(middle);
                result = tiles[i].DistanceToSquared(middle) > least;
            }
        }
    }
    if (!isAnywhere && result) {
        U32 i = 0;
        U32 count = tiles.size();
        bool isOnWay = false;

        for (; i < count && !isOnWay; i++) {
            std::vector<U2DPoint<S32> >::iterator at = std::find(mWay.begin(), mWay.end(), tiles[i]);

            isOnWay = at != mWay.end();
        }
        result = isOnWay;
    }
    return result;
}

void EECPWallManager::FUN_00497f51()
{
    if (mTowns.size() > 0) {
        for (std::vector<WallTown>::iterator i = mTowns.begin(); i != mTowns.end(); ++i) {
            (*i).first->FUN_004fcad3();
            (*i).first = NULL;
            (*i).second = NULL;
        }
        mTowns.clear();
    }
    if (mParts.size() > 0) {
        for (U32 i = 0, count = mParts.size(); i < count; i++)
            mParts[i]->FUN_004fcad3();
        mParts.clear();
    }
    FUN_00497fd2();
}

void EECPWallManager::FUN_00497fd2()
{
    if (mRequest != NULL) {
        mRequest->Dereference();
        mRequest = NULL;
    }
    if (mTown != NULL) {
        mTown->FUN_004fcad3();
        mTown = NULL;
    }
    if (mEnemysTown != NULL) {
        mEnemysTown->FUN_004fcad3();
        mEnemysTown = NULL;
    }
    mIsPlanning = false;
    mWay.clear();
}

void EECPWallManager::FUN_00498017(EEComplexUnit *building)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > sorted;
    GE2DPoint point(0.0f, 0.0f);
    U2DPoint<S32> middle;
    S32 technology = EEUnitClass::GetTechOf(mPlayer->mCivilization->FUN_0046d23b());
    S32 direction = 0;
    U32 index;

    if (building->mClass->mIsInSet9 && !building->mClass->mUnknown61e) {
        std::vector<EEComplexUnit *>::iterator at = std::find(mParts.begin(), mParts.end(), building);

        if (at != mParts.end()) {
            mParts.erase(at);
            building->FUN_004fcad3();
            if (mParts.empty()) {
                FUN_0063580c(mFrom, mTo, tiles);
                middle = tiles[tiles.size() / 2];
                sorted = tiles;
                std::sort(sorted.begin(), sorted.end(), TileSorter(middle));
                if (FUN_00498431(sorted, direction, index)) {
                    mGate = *(sorted.begin() + index);
                    point.SetX((KEPT)sorted[index].GetX());
                    point.SetY((KEPT)sorted[index].GetY());
                    EEMBuildGate *message = new EEMBuildGate(point, technology, direction, mPlayer->GetPlayerNumber());
                    message->Execute();
                    message->Dereference();
                } else
                    mGate = middle;
                mTo.SetXY(0, 0);
                mFrom.SetXY(0, 0);
            }
        }
    } else if (building->mClass->mIndex == kTownCenter || building->mClass->mIndex == kCapitol)
        FUN_00497b0a(building);
}

void EECPWallManager::FUN_004982ac()
{
    Passable_0061e60c passable;
    EEUnitClass *citizen = EEUnitClass::DAT_009418a0[kCitizen];
    EEAIGPGModifierComputerPlayerWallPlanner *planner = NULL;

    if (mTowns.size() > 0) {
        WallTown town = mTowns.back();

        mTowns.pop_back();
        if (town.second != NULL) {
            EEUnit *enemysTown = FUN_004983f5(town.second);

            if (enemysTown != NULL) {
                FUN_00497fd2();
                citizen->FUN_0061e60c(NULL, passable);
                planner = new EEAIGPGModifierComputerPlayerWallPlanner(town.second->GetPlayerNumber(), 0);
                mRequest = DAT_00917d00.FUN_004a15e7(town.second->GetPlayerNumber(), enemysTown->GetTilePoint(),
                                                                town.first->GetTilePoint(), passable, 2, -1, planner, true);
                if (mRequest != NULL) {
                    mWay.clear();
                    mIsPlanning = true;
                    mTown = town.first;
                    mTown->Reference();
                    mEnemysTown = enemysTown;
                    mEnemysTown->Reference();
                    mTo.SetXY(0, 0);
                    mFrom.SetXY(0, 0);
                    mParts.clear();
                }
            }
        }
        town.first->FUN_004fcad3();
        if (planner != NULL)
            planner->Dereference();
    }
}

EEUnit *EECPWallManager::FUN_004983f5(EEPlayer *player)
{
    EEUnit *result = NULL;

#ifdef PORT
    if (mPlayer->PlaysFair()) {                     // what it has seen of them
        for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
            if (unit->GetComplexUnit() != NULL && mPlayer->Knows(unit)
                && (result == NULL || unit->mClass->mIndex == kCapitol))
                result = unit->GetComplexUnit();
        return result;
    }
#endif
    for (EEUnit *unit = (EEUnit *)player->mFirstUnit; unit != NULL && result == NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mClass->mIndex == kCapitol)
            result = unit->GetComplexUnit();
    if (result == NULL && player->mFirstUnit != NULL)
        result = ((EEUnit *)player->mFirstUnit)->GetComplexUnit();
    return result;
}

bool EECPWallManager::FUN_00498431(std::vector<U2DPoint<S32> > &tiles, S32 &direction, U32 &index)
{
    std::vector<EEUnit *> units;
    bool result = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    for (U32 i = 0, count = tiles.size(); i < count && !result; i++) {
        if (map->FUN_004039ac(tiles[i]) != NULL) {
            EEUnit *part = NULL;

            FUN_00636417(tiles[i].GetX(), tiles[i].GetY(), units);
            for (std::vector<EEUnit *>::iterator j = units.begin(); j != units.end() && part == NULL; ++j)
                if ((*j)->mClass->mIsInSet9 && (*j)->mHitPoints > 0)
                    part = *j;
            if (part != NULL) {
                U32 unitClass = part->mClass->mIndex;

                units.clear();
                if (FUN_006028df(part, kGateAlongX, unitClass, units)) {
                    direction = kGateAlongX;
                    index = i;
                    result = true;
                } else if (FUN_006028df(part, kGateAlongY, unitClass, units)) {
                    direction = kGateAlongY;
                    index = i;
                    result = true;
                } else if (FUN_006028df(part, kGateDownwards, unitClass, units)) {
                    direction = kGateDownwards;
                    index = i;
                    result = true;
                } else if (FUN_006028df(part, kGateUpwards, unitClass, units)) {
                    direction = kGateUpwards;
                    index = i;
                    result = true;
                }
            }
        }
    }
    return result;
}

bool EECPWallManager::FUN_004985c9()
{
    std::vector<WallLine> lines;
    std::vector<EEUnit *> unused;
    std::vector<U2DPoint<S32> > gate;
    std::vector<U2DPoint<S32> > way(mRequest->mWay);
    std::vector<U2DPoint<S32> > part;
    std::vector<U2DPoint<S32> > gaps;       // the first and the last of a line's tiles that are between two obstacles
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> units;
    U2DPoint<S32> from;
    U2DPoint<S32> to;
    U2DPoint<S32> left;
    U2DPoint<S32> right;
    U2DRectangle<S32> bounds;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEAIGPGModifierComputerPlayerWallPather *pather = new EEAIGPGModifierComputerPlayerWallPather;
    EECPBuildManager *build = mCivilization->mBuild;
    U32 first = 0;
    U32 best = 0;
    bool result = false;
    S32 half = DAT_008cf6d8[mAttempt].mLength / 2;

    std::reverse(way.begin(), way.end());
    way[0] = mTown->FUN_00409823();
    way[way.size() - 1] = mEnemysTown->FUN_00409823();
    for (U32 i = 0, steps = way.size() - 1; i < steps; i++) {
        from = way[i];
        to = way[i + 1];
        bounds.SetTopLeft(from);
        bounds.SetBottomRight(from);
        bounds.Extend(to);
        DAT_00917d00.FUN_004a189c(mTown, map, to, from, bounds, part, 1, 50, pather, NULL);
        mWay.insert(mWay.end(), part.begin(), part.end());
        mWay.pop_back();
        part.clear();
    }

    U32 start = URound(mWay.size() * DAT_008cf6d8[mAttempt].mFrom);
    U32 end = URound(mWay.size() * DAT_008cf6d8[mAttempt].mTo);
    for (U32 at = start; at < end; at++) {
        from = mWay[at];
        to = mWay[at + 1];
        if (from.GetX() == to.GetX()) {
            left.SetXY(from.GetX() - half, from.GetY());
            right.SetXY(from.GetX() + half, from.GetY());
        } else if (from.GetY() == to.GetY()) {
            left.SetXY(from.GetX(), from.GetY() - half);
            right.SetXY(from.GetX(), from.GetY() + half);
        } else if ((from.GetX() < to.GetX() && from.GetY() < to.GetY())
                   || (from.GetX() > to.GetX() && from.GetY() > to.GetY())) {
            left.SetXY(from.GetX() - half, from.GetY() + half);
            right.SetXY(from.GetX() + half, from.GetY() - half);
        } else {
            left.SetXY(from.GetX() + half, from.GetY() + half);
            right.SetXY(from.GetX() - half, from.GetY() - half);
        }
        FUN_0063580c(left, right, way);
        if (!FUN_004978ee(way)) {
            gaps.clear();
            bool isInGap = false;
            bool isAfterObstacle = false;
            for (U32 i = 0, count = way.size(); i < count; i++) {
                if (map->FUN_004039ac(way[i]) == NULL) {
                    if (isInGap) {
                        isInGap = false;
                        gaps.push_back(U2DPoint<S32>(first, i - 1));
                    }
                    isAfterObstacle = true;
                } else if (DAT_00917bc8.FUN_00425cc3(way[i]) != NULL) {
                    if (isInGap) {
                        isInGap = false;
                        gaps.push_back(U2DPoint<S32>(first, i - 1));
                    }
                    isAfterObstacle = true;
                } else {
                    EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(way[i].GetX(), way[i].GetY());

                    if (continent->mKind == kContinentCliff || continent->mKind == kContinentWater) {
                        if (isInGap) {
                            isInGap = false;
                            gaps.push_back(U2DPoint<S32>(first, i - 1));
                        }
                        isAfterObstacle = true;
                    } else if (isAfterObstacle && !isInGap) {
                        isInGap = true;
                        first = i;
                    }
                }
            }

            bool isFound = false;
            U32 shortest = 99999;
            for (U32 j = 0, gapCount = gaps.size(); j < gapCount; j++) {
                U32 begin = gaps[j].GetX();
                U32 last = gaps[j].GetY();
                U32 length = last - begin + 1;

                if (length >= kGateParts && length < shortest && FUN_00497dc7(way[begin], way[last], false, false)
                    && !build->FUN_00465468(way[begin].GetX(), way[begin].GetY(), 10.0f)
                    && !build->FUN_00465468(way[last].GetX(), way[last].GetY(), 10.0f)) {
                    for (U32 k = 0; k < length - kGateParts; k++) {
                        gate.clear();
                        gate.insert(gate.end(), way.begin() + begin + k, way.begin() + begin + k + kGateParts);
                        if (FUN_006036c7(gate)) {
                            best = j;
                            shortest = length;
                            isFound = true;
                            break;
                        }
                    }
                }
            }
            if (isFound) {
                U32 begin = gaps[best].GetX();
                U32 last = gaps[best].GetY();

                lines.push_back(WallLine(way[begin], way[last]));
                mLines.clear();
            } else {
                for (U32 j = 0, gapCount = gaps.size(); j < gapCount; j++) {
                    left = way[gaps[j].GetX()];
                    right = way[gaps[j].GetY()];
                    FUN_0063580c(left, right, tiles);
                    FUN_0063646b(tiles, units);
                    if (FUN_00497dc7(left, right, true, false) && units.empty()
                        && std::find_if(mLines.begin(), mLines.end(), IsSameLine(left, right)) == mLines.end()) {
                        bool isTaken = false;

                        for (std::vector<U2DPoint<S32> >::iterator k = tiles.begin(); k != tiles.end() && !isTaken; ++k)
                            isTaken = build->FUN_004655a4((*k).GetX(), (*k).GetY(), 100.0f)
                                || build->FUN_00465468((*k).GetX(), (*k).GetY(), 10.0f);
                        if (!isTaken)
                            mLines.push_back(WallLine(left, right));
                    }
                }
            }
        }
    }
    if (lines.size() > 0)
        result = FUN_004993da(lines, mFrom, mTo);
    if (pather != NULL)
        pather->Dereference();
    return result;
}

bool EECPWallManager::FUN_0049916a()
{
    return mRequest != NULL ? mRequest->mIsDone : false;
}

S32 EECPWallManager::FUN_00499178(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count;
    U32 i;
    U32 id;
    U32 number;
    WallTown town(NULL, NULL);

    FUN_00497f51();
    result = file.Read(count);
    if (result == keseOK) {
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK) {
                town.first = (EEComplexUnit *)id;
                result = file.Read(number);
                if (result == keseOK) {
                    town.second = (EEPlayer *)number;
                    mTowns.push_back(town);
                }
            }
        }
    }
    result = file.Read(count);
    if (result == keseOK) {
        for (i = 0; i < count && result == keseOK; i++) {
            result = file.Read(id);
            if (result == keseOK)
                mParts.push_back((EEComplexUnit *)id);
        }
    }
    if (result == keseOK)
        result = mGate.Load(file);
    if (result == keseOK)
        result = mFrom.Load(file);
    if (result == keseOK)
        result = mTo.Load(file);
    if (result == keseOK)
        result = file.Read(mUnknown70);
    if (result == keseOK)
        result = file.Read(mUnknown74);
    if (result == keseOK)
        result = file.Read(mUnknown7c);
    if (result == keseOK)
        result = file.Read(mIsAwaited);
    if (result == keseOK)
        result = file.Read(mNextTime);
    return result;
}

inline EEAIPathSubSector *FindSubSector(U32 x, const S32 &y)        // (our name)
{
    return DAT_00917bc8.FUN_0042c52f(x, y);
}

inline EEAIPathSubSector *FindSubSector(const U2DPoint<S32> &tile)  // (our name)
{
    U32 x = tile.GetX();
    return DAT_00917bc8.FUN_0042c52f(x, tile.GetY());
}

bool EECPWallManager::FUN_004992da()
{
    std::vector<SubSectorPair> between;
    bool result = false;

    if (mRequest != NULL && mTown != NULL) {
        const U2DPoint<S32> &tile = mRequest->mWay.back();
        EEAIPathSubSector *last = FindSubSector(tile);
        EEAIPathSubSector *there = FindSubSector(mTown->mTileX, mTown->mTileY);

        if (last != there && !last->FUN_0041e7c3(there))
            result = false;
        else {
            result = true;
            last->FUN_0042e988(there->mID, between);
            for (U32 i = 0, count = between.size(); i < count && result; i++)
                if (between[i].first->mKind != kPathAreaGate && between[i].second->mKind != kPathAreaGate)
                    result = true;
                else
                    result = false;
        }
    }
    SPEND(8, mWay.size());
    return result;
}

bool EECPWallManager::FUN_004993da(std::vector<WallLine> &lines, U2DPoint<S32> &from, U2DPoint<S32> &to)
{
    std::vector<U2DPoint<S32> > tiles;
    EETechTree *techTree = mPlayer->mTechTree;
    S32 wall = mCivilization->FUN_0046d3c7();
    bool result = false;

    if (techTree != NULL) {
        EETechTreeNode *technology = techTree->FUN_004019a1(EEUnitClass::GetTechOf(wall));

        if (technology != NULL) {
            S32 length = DAT_008cf6d8[mAttempt].mLength;

            std::sort(lines.begin(), lines.end(), TownLineSorter(mTown, (KEPT)(length * length)));
            for (U32 i = 0, count = lines.size(); i < count && !result; i++) {
                FUN_0063580c(lines[i].mFrom, lines[i].mTo, tiles);
                if (mPlayer->FUN_00557115(technology, 32, tiles.size())) {
                    result = true;
                    from = lines.begin()[i].mFrom;
                    to = lines[i].mTo;
                }
            }
        }
    }
    return result;
}

bool EECPWallManager::FUN_00499577(std::vector<WallLine> &lines, U2DPoint<S32> &from, U2DPoint<S32> &to)
{
    std::vector<WallLine> sorted(lines);
    std::vector<EEUnit *> gates;
    std::vector<U2DPoint<S32> > tiles;
    EETechTree *techTree = mPlayer->mTechTree;
    bool result = false;
    EETechTreeNode *technology = techTree->FUN_004019a1(EEUnitClass::GetTechOf(mCivilization->FUN_0046d3c7()));

    U32 number = mPlayer->GetPlayerNumber();

    FUN_006363cd(mCivilization->FUN_0046d23b(), number, gates);
    for (std::vector<EEUnit *>::iterator i = gates.begin(); i != gates.end() && !result; ++i) {
        std::sort(sorted.begin(), sorted.end(), TileLineSorter((*i)->FUN_00409823()));
        for (std::vector<WallLine>::iterator j = sorted.begin(); j != sorted.end() && !result; ++j) {
            FUN_0063580c((*j).mFrom, (*j).mTo, tiles);
            result = mPlayer->FUN_00557115(technology, 32, tiles.size());
            if (result) {
                from = (*j).mFrom;
                to = (*j).mTo;
            }
        }
    }

    U2DPoint<S32> start = mCivilization->mBuild->mStart;
    if (!result && start.GetX() != kOffTheMap && start.GetY() != kOffTheMap) {
        sorted = lines;
        std::sort(sorted.begin(), sorted.end(), TileLineSorter(start));
        for (std::vector<WallLine>::iterator j = sorted.begin(); j != sorted.end() && !result; ++j) {
            FUN_0063580c((*j).mFrom, (*j).mTo, tiles);
            result = mPlayer->FUN_00557115(technology, 32, tiles.size());
            if (result) {
                from = (*j).mFrom;
                to = (*j).mTo;
            }
        }
    }
    return result;
}

void EECPWallManager::FUN_004997ee(std::vector<EEReplacedUnit> &units)
{
    for (std::vector<EEReplacedUnit>::iterator i = units.begin(); i != units.end(); ++i) {
        std::vector<EEComplexUnit *>::iterator at = std::find(mParts.begin(), mParts.end(), (*i).mFrom);

        if (at != mParts.end()) {
            at = mParts.erase(at);
            mParts.insert(at, (*i).mTo);
            (*i).mFrom->FUN_004fcad3();
            (*i).mTo->Reference();
        }
    }
}

S32 EECPWallManager::FUN_004998a7(U32 major, U32 minor)
{
    WallTown town(NULL, NULL);
    std::vector<WallTown> towns;
    std::vector<EEComplexUnit *> parts;
    std::vector<EEComplexUnit *> unused;
    EEComplexUnit *unit;
    U32 i;

    towns = mTowns;
    mTowns.clear();
    for (i = 0; i < towns.size(); i++) {
        town = towns[i];
        if ((S32)town.first != -1) {
            unit = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)town.first));

            if (unit != NULL) {
                EEPlayer *player = dynamic_cast<EEPlayer *>(EEWorld::DAT_00918300.GetPlayer((U32)town.second));

                if (player != NULL) {
                    town.first = unit;
                    town.first->Reference();
                    town.second = player;
                    mTowns.push_back(town);
                }
            }
        }
    }
    parts = mParts;
    mParts.clear();
    for (i = 0; i < parts.size(); i++) {
        unit = parts[i];
        if ((S32)unit != -1) {
            unit = dynamic_cast<EEComplexUnit *>((EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)unit));
            if (unit != NULL) {
                unit->Reference();
                mParts.push_back(unit);
            }
        }
    }
    mNextTime += gPhysicsThread->mTime;
    return 0;
}

void FUN_00499a65()
{
    for (U32 i = 0; i < kAttempts; i++) {
        DAT_008cf6d8[i].mTo = 0.0f;
        DAT_008cf6d8[i].mFrom = 0.0f;
        DAT_008cf6d8[i].mLength = 0;
    }
}

inline U32 GetSavedID(EEComplexUnit *unit)          // (our name)
{
    U32 id = unit != NULL ? unit->mUnitID : -1;
    return id;
}

S32 EECPWallManager::FUN_00499a82(U32 major, U32 minor, FSFile &file)
{
    S32 result;
    U32 count;
    U32 i;
    U32 id;
    U32 number;
    U32 time;

    if (mIsPlanning && !FUN_0049916a()) {
        FUN_00497b0a(mTown);
        FUN_00497fd2();
    }
    count = mTowns.size();
    result = file.Write(count);
    if (result == keseOK) {
        for (i = 0; i < count && result == keseOK; i++) {
            WallTown town = mTowns[i];

            id = GetSavedID(town.first);
            result = file.Write(id);
            if (result == keseOK) {
                number = town.second->GetPlayerNumber();
                result = file.Write(number);
            }
        }
    }
    count = mParts.size();
    result = file.Write(count);
    if (result == keseOK) {
        for (i = 0; i < count && result == keseOK; i++) {
            id = GetSavedID(mParts[i]);
            result = file.Write(id);
        }
    }
    if (result == keseOK)
        result = mGate.Save(file);
    if (result == keseOK)
        result = mFrom.Save(file);
    if (result == keseOK)
        result = mTo.Save(file);
    if (result == keseOK)
        result = file.Write(mUnknown70);
    if (result == keseOK)
        result = file.Write(mUnknown74);
    if (result == keseOK)
        result = file.Write(mUnknown7c);
    if (result == keseOK)
        result = file.Write(mIsAwaited);
    if (result == keseOK) {
        time = mNextTime - gPhysicsThread->mTime;
        result = file.Write(time);
    }
    return result;
}

void EECPWallManager::FUN_00499c34(EEUnit *unit)
{
    if (unit->mClass->mIsInSet9 && unit->FUN_005f3487() && mIsAwaited) {
        EEComplexUnit *part = unit->GetComplexUnit();

        unit->Reference();
        mParts.push_back(part);
    }
}

void EECPWallManager::FUN_00499c79(EEUnit *unit, bool isReplaced)
{
    std::vector<U2DPoint<S32> > tiles;
    EEComplexUnit *building = unit->GetComplexUnit();

    if (!isReplaced && building != NULL) {
        if (building->mClass->mIsInSet9 && !building->mClass->mUnknown61e && building->mClass->mClassType != kClassGate) {
            if (IsSomewhere(mFrom) && IsSomewhere(mTo)) {
                FUN_0063580c(mFrom, mTo, tiles);
                std::vector<U2DPoint<S32> >::iterator at = std::find(tiles.begin(), tiles.end(), unit->GetTilePoint());

                if (at != tiles.end()) {
                    for (U32 i = 0, count = mParts.size(); i < count; i++)
                        mParts[i]->FUN_004fcad3();
                    mParts.clear();
                    return;
                }
            }
            mCivilization->mBuild->FUN_00468189(unit->mClass->mIndex, unit->mTileX, unit->mTileY);
        } else {
            std::vector<WallTown>::iterator at;

            while ((at = std::find_if(mTowns.begin(), mTowns.end(), IsTown(building))) != mTowns.end()) {
                (*at).first->FUN_004fcad3();
                mTowns.erase(at);
            }
        }
    }
}

void EECPWallManager::FUN_00499e20(U32 time)
{
    std::vector<EEUnit *> units;
    U2DPoint<S32> tile;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 wall = mCivilization->FUN_0046d3c7();
    bool isWithoutSea = map != NULL && map->GetIsWithoutSea();

    if (DAT_008cf6d8[0].mLength == 0) {
        if (!isWithoutSea && gArtificialIntelligence->mPlayers.size() <= 2) {
            DAT_008cf6d8[0].mFrom = 0.45f;
            DAT_008cf6d8[0].mTo = 0.55f;
            DAT_008cf6d8[0].mLength = 20;
            DAT_008cf6d8[1].mFrom = 0.45f;
            DAT_008cf6d8[1].mTo = 0.55f;
            DAT_008cf6d8[1].mLength = 30;
            DAT_008cf6d8[2].mFrom = 0.45f;
            DAT_008cf6d8[2].mTo = 0.55f;
            DAT_008cf6d8[2].mLength = 40;
            DAT_008cf6d8[3].mFrom = 0.3f;
            DAT_008cf6d8[3].mTo = 0.4f;
            DAT_008cf6d8[3].mLength = 20;
            DAT_008cf6d8[4].mFrom = 0.3f;
            DAT_008cf6d8[4].mTo = 0.4f;
            DAT_008cf6d8[4].mLength = 30;
            DAT_008cf6d8[5].mFrom = 0.3f;
            DAT_008cf6d8[5].mTo = 0.4f;
            DAT_008cf6d8[5].mLength = 40;
            DAT_008cf6d8[6].mFrom = 0.15f;
            DAT_008cf6d8[6].mTo = 0.25f;
            DAT_008cf6d8[6].mLength = 20;
            DAT_008cf6d8[7].mFrom = 0.15f;
            DAT_008cf6d8[7].mTo = 0.25f;
            DAT_008cf6d8[7].mLength = 30;
            DAT_008cf6d8[8].mFrom = 0.15f;
            DAT_008cf6d8[8].mTo = 0.25f;
            DAT_008cf6d8[8].mLength = 40;
        } else {
            DAT_008cf6d8[0].mFrom = 0.15f;
            DAT_008cf6d8[0].mTo = 0.25f;
            DAT_008cf6d8[0].mLength = 20;
            DAT_008cf6d8[1].mFrom = 0.15f;
            DAT_008cf6d8[1].mTo = 0.25f;
            DAT_008cf6d8[1].mLength = 30;
            DAT_008cf6d8[2].mFrom = 0.15f;
            DAT_008cf6d8[2].mTo = 0.25f;
            DAT_008cf6d8[2].mLength = 40;
            DAT_008cf6d8[3].mFrom = 0.3f;
            DAT_008cf6d8[3].mTo = 0.4f;
            DAT_008cf6d8[3].mLength = 20;
            DAT_008cf6d8[4].mFrom = 0.3f;
            DAT_008cf6d8[4].mTo = 0.4f;
            DAT_008cf6d8[4].mLength = 30;
            DAT_008cf6d8[5].mFrom = 0.3f;
            DAT_008cf6d8[5].mTo = 0.4f;
            DAT_008cf6d8[5].mLength = 40;
            DAT_008cf6d8[6].mFrom = 0.45f;
            DAT_008cf6d8[6].mTo = 0.55f;
            DAT_008cf6d8[6].mLength = 20;
            DAT_008cf6d8[7].mFrom = 0.45f;
            DAT_008cf6d8[7].mTo = 0.55f;
            DAT_008cf6d8[7].mLength = 30;
            DAT_008cf6d8[8].mFrom = 0.45f;
            DAT_008cf6d8[8].mTo = 0.55f;
            DAT_008cf6d8[8].mLength = 40;
        }
    }
    if (mPlayer->mTechTree->GetCurrentEpoch() >= 2) {
        if (mIsPlanning) {
            if (FUN_0049916a()) {
                if (FUN_004992da()) {
                    tile = DAT_00917bc8.GetArea(mPlayer->FUN_00430ed6(mTown))->FUN_004115b4();
                    if (mCivilization->mUnits->FUN_0048f41c(tile, wall) != NULL) {
                        if (FUN_004985c9()) {
                            FUN_00497c3f(mFrom, mTo, wall, true);
                            mAttempt = 0;
                            mLines.clear();
                            FUN_00497b0a(mTown);
                        } else if (++mAttempt == kAttempts) {
                            mAttempt = 0;
                            if (FUN_00499577(mLines, mFrom, mTo)) {
                                FUN_00497c3f(mFrom, mTo, wall, true);
                                mLines.clear();
                                FUN_00497b0a(mTown);
                            }
                        } else {
                            mTown->Reference();
                            mTowns.push_back(WallTown(mTown, mEnemysTown->GetPlayer()));
                        }
                    } else {
                        mTown->Reference();
                        mTowns.push_back(WallTown(mTown, mEnemysTown->GetPlayer()));
                        mNextTime = time + 5000;
                    }
                }
                FUN_00497fd2();
            }
        } else if (mPlayer->mBuildsAndRepairs && mParts.empty() && time >= mNextTime) {
            if (mTowns.size() > 0) {
                mNextTime = time + 30000;
                if (mNextTime > 0) {
                    if (IsSomewhere(mGate)) {
                        bool isThere = false;

                        FUN_00636417(mGate.GetX(), mGate.GetY(), units);
                        for (std::vector<EEUnit *>::iterator i = units.begin(); i != units.end() && !isThere; ++i)
                            isThere = ((*i)->mClass->mClassType == kClassGate || (*i)->mClass->mIsInSet9) && (*i)->mHitPoints > 0;

                        EEAIPathSubSector *subSector = DAT_00917bc8.FUN_0042c52f(mGate.GetX(), mGate.GetY());
                        if (isThere && subSector->mKind != kPathAreaGate && subSector->mKind != kPathAreaWall)
                            mNextTime = time + 10000;
                        else
                            FUN_004982ac();
                    } else
                        FUN_004982ac();
                }
            } else
                mNextTime = time + 300000;
        }
    }
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
void (EECPWallManager::*gWallManagerReset)() = &EECPWallManager::FUN_004998a2;
#endif
