#define U2DPOINT_INLINE     // its constructor is inline here
#include "EECPResourceManager.h"

#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "EECPResourceCenter.h"
#include "EEAIContinentManager.h"
#include "EECPBuildManager.h"
#include "EECPCivilizationManager.h"
#include "EECPCombatManager.h"
#include "EECPPersonnel.h"
#include "EECPUnitManager.h"
#include "EEComputerPlayer.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EESelectedGroup.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUCBasicCitizen.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUGLoadGarrison.h"
#include "EEUGLoadTransport.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "TileTests.h"
#include "UnitAIWords.h"
#include "UnitClassRows.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../../port/FairComputer.h"
#include "../common/Fixes.h"
#endif

#include <algorithm>
#include <math.h>

// never used
const UString EECPResourceManager::DAT_008cf698("EECPResourceManager-Data");

const U32 kGatherersEach = 22;          // the row of dbworld: how many may gather from one resource
const S32 kBoatsMost = 8;
const S32 kClassCitizen = 6;            // class types
const S32 kClassFishingBoat = 22;
const S32 kFamilyAnimal = 17;
const S32 kFamilyFish = 18;
const U32 kSetSettlements = 0x2b;       // sets of units, for FUN_006363cd
const U32 kSetTownCenters = 0x23;
const U32 kSetCapitols = 0x29;
const U32 kSetDocks = 0x24;
const U32 kCarriesCitizens = 290007;    // EEComplexUnit::mUnknown324

// (our name) the smaller of two
inline U32 Least(U32 a, U32 b) { return a < b ? a : b; }

// (our name) the forests nearest to a tile first
struct NearestAreaSorter {
    NearestAreaSorter(U2DPoint<S32> from) : mFrom(from) {}
    bool operator()(U16 a, U16 b);              // ee:00489dca

    U2DPoint<S32> mFrom;
};

// (our name) the docks, buildings and fish nearest to a tile first
struct NearestDockSorter {
    NearestDockSorter(const U2DPoint<S32> &from) : mFrom(from) {}
    NearestDockSorter(S32 y, S32 x) { mFrom.SetXY(x, y); }
    bool operator()(EEUnit *a, EEUnit *b) const;    // ee:0042f51a, as UnitSorter's

    U2DPoint<S32> mFrom;
};

// (our name) the units nearest to a tile first
struct NearestResourceSorter {
    NearestResourceSorter(U2DPoint<S32> from) : mFrom(from) {}
    bool operator()(EEUnit *a, EEUnit *b);      // ee:00489ee0

    U2DPoint<S32> mFrom;
};

// These two were compiled without optimisation. The names of their locals decide
// where these are in the frame.
#pragma optimize("", off)
bool NearestAreaSorter::operator()(U16 a, U16 b)
{
    U2DPoint<S32> tile;
    U2DPoint<S32> otherTile;
    EEAIForest *forest;
    S32 distance;
    S32 thatDistance;
    bool result = false;

    forest = DAT_00917bc8.GetForest(a);
    if (forest != NULL) {
        tile = forest->FUN_004113e2(mFrom);
        forest = DAT_00917bc8.GetForest(b);
        if (forest != NULL) {
            otherTile = forest->FUN_004113e2(mFrom);
            distance = mFrom.DistanceToSquared(tile);
            thatDistance = mFrom.DistanceToSquared(otherTile);
            result = distance < thatDistance;
        }
    }
    return result;
}

bool NearestResourceSorter::operator()(EEUnit *a, EEUnit *b)
{
    U2DPoint<S32> tile(a->GetTileX(), a->GetTileY());
    U2DPoint<S32> otherTile(b->GetTileX(), b->GetTileY());
    S32 distance = mFrom.DistanceToSquared(tile);
    S32 thatDistance = mFrom.DistanceToSquared(otherTile);
    bool result = distance < thatDistance;

    return result;
}
bool NearestDockSorter::operator()(EEUnit *a, EEUnit *b) const
{
    U2DPoint<S32> first(a->mTileX, a->mTileY);
    S32 distance = mFrom.DistanceToSquared(first);
    U2DPoint<S32> second(b->mTileX, b->mTileY);
    S32 thatDistance = mFrom.DistanceToSquared(second);

    return distance < thatDistance;
}
#pragma optimize("", on)

// (our name) whether fewer than so many gather from it
inline bool HasRoom(EEUnit *unit, U32 most)
{
    bool result = false;

    if (unit != NULL)
        result = EEWorld::DAT_00918300.FUN_0052e5f7(unit) < most;
    return result;
}

EECPResourceManager::EECPResourceManager(EECPCivilizationManager *civilization) : mCivilization(civilization)
{
    U32 i;

    for (i = 0; i < kResourceCount; i++) {
        mNeeded[i] = 0;
        mWanted[i] = 0;
    }
    for (i = 0; i < kResourceCount; i++)
        mUnknown180[i] = false;
    mIsActive = false;
    mHasStarted = false;
    mBoatTime = 0;
    mUnknown170 = 0;
    mBalanceTime = 0;
    mGatherTime = 0;
    mCleanTime = 0;
}

EECPResourceManager::~EECPResourceManager()
{
    U32 i;

    for (i = 0; i < kResourceCount; i++) {
        mStorages[i].clear();
        while (mGatherers[i].size() > 0) {
            mGatherers[i].back()->FUN_004fcad3();
            mGatherers[i].pop_back();
        }
    }
    mForests.clear();
    for (i = 0; i < mAnimals.size(); i++)
        mAnimals[i]->FUN_004fcad3();
    mAnimals.clear();
    for (i = 0; i < mFish.size(); i++)
        mFish[i]->FUN_004fcad3();
    mFish.clear();
}

void EECPResourceManager::FUN_0048a1ae(std::deque<EEComplexUnit *> &idle)
{
    std::deque<EEComplexUnit *>::iterator at;

    for (at = idle.begin(); at != idle.end();)
        if ((*at)->IsIdle())
            ++at;
        else
            at = idle.erase(at);
    for (at = idle.begin(); at != idle.end(); ++at) {
        EEUnit *resource = FUN_0048c204(kGold, *at, false);

        if (resource == NULL)
            resource = FUN_0048c204(kIron, *at, false);
        if (resource == NULL)
            resource = FUN_0048c204(kStone, *at, false);
        if (resource == NULL)
            resource = FUN_0048c060(1, *at);
        if (resource != NULL)
            FUN_0048c81c(*at, resource, NULL);
    }
}

void EECPResourceManager::FUN_0048a2b9(std::deque<EEComplexUnit *> &idle)
{
    std::deque<EEComplexUnit *>::iterator at;

    for (at = idle.begin(); at != idle.end();)
        if ((*at)->IsIdle())
            ++at;
        else
            at = idle.erase(at);
    for (at = idle.begin(); at != idle.end(); ++at) {
        EEComplexUnit *dock = FUN_0048c424(*at);

        if (dock != NULL) {
            EEUnit *fish = FUN_0048bd93(dock);

            if (fish != NULL)
                FUN_0048c81c(*at, fish, NULL);
        }
    }
}

void EECPResourceManager::FUN_0048a382(std::vector<EEComplexUnit *> &citizens, EEUnit *resource)
{
    std::vector<U32> classes;
    std::vector<U32> others;
    EEComputerPlayer *player = mCivilization->mPlayer;
    EECPUnitManager *units = mCivilization->mUnits;
    EECPCombatManager *combat = player->mCombatManager;
    U32 transportClass = mCivilization->FUN_0046d0ef();
    bool isMissing = true;

    SPEND(8, classes.size());
    if (transportClass != 0) {
        std::deque<EEComplexUnit *> *transports = units->FUN_0048f8af(transportClass);
        EECPPersonnelRequest *request;

        classes.push_back(transportClass);
        request = combat->GetPersonnel()->FUN_00482f68(classes, others, 0);
        if (request->mPresent == 1) {
            EEComplexUnit *transport;

            transport = request->FUN_00444760();
            transport->SetUnknown324(kCarriesCitizens);
            request->FUN_00482028();
            player->FUN_005553de(transport);
            isMissing = false;
            if (FUN_0048cc10(citizens, transport, resource)) {
                player->FUN_0043deb4();
            } else {
                transport->SetUnknown341(false);
                combat->FUN_00471f29(transport);
            }
        } else {
            request->FUN_0048199a();
        }
        combat->mPersonnel->FUN_00482908(request->mNumber);
        request->Dereference();
        if (isMissing && (transports == NULL || transports->size() < 4) && !units->FUN_0048e9d8(transportClass)
            && !units->FUN_0048ea2e(transportClass))
            units->FUN_0048fb70(transportClass, 1, 0, 0);
    }
}

void EECPResourceManager::FUN_0048a4ec(EEComplexUnit *unit, U32 resource)
{
    std::deque<EEComplexUnit *>::iterator at =
        std::find(mGatherers[resource].begin(), mGatherers[resource].end(), unit);

    if (at == mGatherers[resource].end()) {
        mGatherers[resource].push_back(unit);
        unit->Reference();
    }
}

void EECPResourceManager::FUN_0048a554()
{
    std::vector<EEUnit *> resources;
    std::vector<EEComplexUnit *> working;
    std::vector<EEComplexUnit *> others;        // those on another island
    std::deque<EEComplexUnit *>::iterator at;
    std::deque<EEComplexUnit *> citizens;
    std::deque<EEComplexUnit *> boats;
    EEComputerPlayer *player = mCivilization->mPlayer;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U16 home = 0;
#ifdef PORT
    U32 most = mCivilization->mPlayer->mMostGatherers;          // a power changes it
#else
    U32 most = DAT_00917bb0.GetField_10(kGatherersEach);
#endif
    bool isIslands;
    U32 resource;
    U32 i;
    U32 count;
    EEComplexUnit *unit;

    isIslands = map != NULL && map->GetIsApart();
    if (isIslands) {
        const U2DPoint<S32> &start = mCivilization->mBuild->GetStart();

        if (start.GetX() != kOffTheMap)
            home = DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY());
    }
    for (at = mGatherers[0].begin(); at != mGatherers[0].end(); ++at) {
        unit = *at;
        EEUnitGoal *goal = unit->mUnknown1ec;
        EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
        EEUnitGoal *sameGoal = unit->mUnknown1ec;
        EEUGGather *gather = dynamic_cast<EEUGGather *>(sameGoal);

        if ((gather != NULL && gather->GetResourceTarget() != NULL)
            || (attack != NULL && attack->GetTargetUnit()->GetClass()->mFamily == kFamilyAnimal))
            working.push_back(unit);
    }
    for (i = 0, count = working.size(); i < count; i++) {
        FUN_0048b662(working[i]);
        U32 its = working[i]->mResource;

        FUN_0048a4ec(working[i], its);
    }
    for (resource = 0; resource < kResourceCount; resource++) {
        std::deque<EEComplexUnit *> &gatherers = mGatherers[resource];

        for (at = gatherers.begin(); at != gatherers.end(); ++at) {
            unit = *at;
            EEUnitGoal *goal = unit->mUnknown1ec;
            EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);

            if (unit->mUnknown33b || unit->mUnknown341)
                continue;
            if (unit->GetClass()->mClassType == kClassFishingBoat) {
                if (resource == 0)
                    boats.push_back(unit);
            } else if (unit->mCitizenBuildQueue.size() == 0 && unit->mHitPoints > 0 && unit->mTileX != kOffTheMap
                       && unit->mTileY != kOffTheMap
                       && (goal == NULL
                           || (gather != NULL && gather->mIsWaiting && unit->mCurrentPhysicsAction != 0))) {
                citizens.push_back(unit);
            }
        }
    }
    if (citizens.size() > 0) {
        for (resource = kFood; resource < kResourceCount; resource++) {
            U32 missing;
            EEUnit *target;

            if (mWanted[resource] <= mGatherers[resource].size())
                continue;
            missing = mWanted[resource] - mGatherers[resource].size();
            if (resource == kFood && missing > 0 && player->mUnknownefa && boats.size() < kBoatsMost
                && gPhysicsThread->mTime >= mBoatTime) {
                mCivilization->mUnits->FUN_0048fb05(1);
                mBoatTime = gPhysicsThread->mTime + 30000;
            }
            missing = Least(missing, boats.size() + citizens.size());
            if (missing > 0 || (player->FUN_0043123a() && (resource == kStone || resource == kGold || resource == kIron))) {
                switch (resource) {
                case kFood:
                    target = FUN_0048bba8(true, true, citizens.size() > 0 ? citizens.front() : NULL);
                    if (target != NULL) {
                        count = Least(missing, citizens.size());
                        while (target != NULL && count > 0) {
                            if (EEWorld::DAT_00918300.FUN_0052e5f7(target) < most) {
                                unit = citizens.front();
                                citizens.pop_front();
                                FUN_0048c81c(unit, target, NULL);
                                missing--;
                                count--;
                            } else {
                                target = FUN_0048bba8(true, true, citizens.size() > 0 ? citizens.front() : NULL);
                            }
                        }
                    }
                    if (missing > 0) {
                        FUN_0048bfd0(Least(missing, citizens.size()), resources);
                        for (i = 0, count = resources.size(); i < count; i++) {
                            unit = citizens.front();
                            citizens.pop_front();
                            FUN_0048c81c(unit, resources[i], NULL);
                            missing--;
                        }
                    }
                    if (missing > 0) {
                        FUN_0048ba3b(Least(missing, citizens.size()), true, resources);
                        for (i = 0, count = resources.size(); i < count; i++) {
                            unit = citizens.front();
                            U2DPoint<S32> from = unit->GetTilePoint();
                            U2DPoint<S32> to(resources[i]->GetTileX(), resources[i]->GetTileY());
                            U16 area = DAT_00917bc8.FUN_00425f9f(to, 2);

                            if (DAT_00917bc8.FUN_00425f9f(from, 2) == area) {
                                citizens.pop_front();
                                FUN_0048c81c(unit, resources[i], NULL);
                                missing--;
                            }
                        }
                    }
                    if (missing > 0) {
                        target = FUN_0048bba8(false, true, citizens.size() > 0 ? citizens.front() : NULL);
                        if (target != NULL) {
                            count = Least(missing, citizens.size());
                            while (target != NULL && count > 0) {
                                if (EEWorld::DAT_00918300.FUN_0052e5f7(target) < most) {
                                    unit = citizens.front();
                                    citizens.pop_front();
                                    FUN_0048c81c(unit, target, NULL);
                                    missing--;
                                    count--;
                                } else {
                                    target = FUN_0048bba8(false, true, citizens.size() > 0 ? citizens.front() : NULL);
                                }
                            }
                        }
                    }
                    if (missing > 0) {
                        target = FUN_0048bba8(false, false, citizens.size() > 0 ? citizens.front() : NULL);
                        if (target != NULL) {
                            count = Least(missing, citizens.size());
                            while (target != NULL && count > 0) {
                                if (EEWorld::DAT_00918300.FUN_0052e5f7(target) < most) {
                                    unit = citizens.front();
                                    citizens.pop_front();
                                    FUN_0048c81c(unit, target, NULL);
                                    missing--;
                                    count--;
                                } else {
                                    target = FUN_0048bba8(false, false, citizens.size() > 0 ? citizens.front() : NULL);
                                }
                            }
                        }
                    }
                    if (missing > 0) {
                        FUN_0048ba3b(Least(missing, citizens.size()), false, resources);
                        for (i = 0, count = resources.size(); i < count; i++) {
                            unit = citizens.front();
                            U2DPoint<S32> from = unit->GetTilePoint();
                            U2DPoint<S32> to(resources[i]->GetTileX(), resources[i]->GetTileY());
                            U16 area = DAT_00917bc8.FUN_00425f9f(to, 2);

                            if (DAT_00917bc8.FUN_00425f9f(from, 2) == area) {
                                citizens.pop_front();
                                FUN_0048c81c(unit, resources[i], NULL);
                                missing--;
                            }
                        }
                    }
                    if (missing > 0 && !player->mUnknownefa && player->FUN_00555710(kFarm, 32, NULL)) {
                        FUN_0048bf4f(Least(missing, citizens.size()), resources);
                        for (i = 0, count = resources.size(); i < count; i++) {
                            unit = citizens.front();
                            citizens.pop_front();
                            unit->FUN_005f05bd(new EEUGBuildRepair(player, resources[i], true), false, 0);
                            unit->FUN_005efcf0(kStateMoveToRepairSite);
                            unit->GetClass()->FUN_0061ad41(unit);
                            missing--;
                        }
                    }
                    if (missing > 0 && player->mUnknownefa) {
                        if (mWanted[resource] - mGatherers[resource].size() > boats.size()
                            && boats.size() < kBoatsMost && gPhysicsThread->mTime >= mBoatTime) {
                            mCivilization->mUnits->FUN_0048fb05(1);
                            mBoatTime = gPhysicsThread->mTime + 30000;
                        }
                        for (i = 0, count = boats.size(); i < count; i++) {
                            unit = boats.front();
                            EEComplexUnit *dock = FUN_0048c424(unit);

                            if (dock == NULL)
                                break;
                            target = FUN_0048bd93(dock);
                            if (target == NULL)
                                break;
                            boats.pop_front();
                            FUN_0048c81c(unit, target, NULL);
                        }
                    }
                    break;
                case kWood:
                    target = FUN_0048c060(missing, citizens.size() > 0 ? citizens.front() : NULL);
                    if (target != NULL)
                        for (count = Least(missing, citizens.size()); count > 0 && citizens.size() > 0; count--) {
                            unit = citizens.front();
                            citizens.pop_front();
                            FUN_0048c81c(unit, target, NULL);
                        }
                    break;
                case kStone:
                case kGold:
                case kIron:
                    target = FUN_0048c204(resource, citizens.size() > 0 ? citizens.front() : NULL, true);
                    if (target != NULL) {
                        count = Least(missing, citizens.size());
                        while (target != NULL && count > 0) {
                            if (EEWorld::DAT_00918300.FUN_0052e5f7(target) < most) {
                                unit = citizens.front();
                                citizens.pop_front();
                                FUN_0048c81c(unit, target, NULL);
                                missing--;
                                count--;
                            } else {
                                target = FUN_0048c204(resource, citizens.size() > 0 ? citizens.front() : NULL, true);
                            }
                        }
                    }
                    if ((missing > 0 || player->FUN_0043123a()) && isIslands) {
                        target = FUN_0048c204(resource, NULL, true);
                        if (target != NULL) {
                            while (citizens.size() > 0) {
                                unit = citizens.front();
                                citizens.pop_front();
#ifdef PORT
                                U16 its = DAT_00917bc8.FUN_0041e111(unit);
                                if ((home == 0 || DAT_00917bc8.AreJoined(its, home, player))
                                    && !(IsConquest() && DAT_00917bc8.AreJoined(its, DAT_00917bc8.FUN_0041e111(target), player)))
#else
                                if (home == 0 || DAT_00917bc8.FUN_0041e111(unit) == home)
#endif
                                    others.push_back(unit);
                            }
                            if (others.size() > 0)
                                FUN_0048a382(others, target);
                        }
                    }
                    break;
                }
            }
        }
        if (citizens.size() > 0)
            FUN_0048a1ae(citizens);
    }
    if (boats.size() > 0)
        FUN_0048a2b9(boats);
}

void EECPResourceManager::FUN_0048b2d5(EEComplexUnit *citizen)
{
    EETechTree *tree = mCivilization->mPlayer->mTechTree;
    EETechTreeNode *technology = tree->FUN_004019a1(EEUnitClass::GetTechOf(kCitizen));
    EEUnitGoal *goal;

    FUN_0048b662(citizen);
    goal = citizen->mUnknown1ec;
    if (dynamic_cast<EEUGLoadGarrison *>(goal) == NULL)
        FUN_0048b9e9(technology, 1);
}

void EECPResourceManager::FUN_0048b344(EEComplexUnit *unit)
{
    FUN_0048b662(unit);
    if (unit->mCitizenBuildQueue.size() == 0)
        FUN_0048a4ec(unit, 0);
}

bool EECPResourceManager::FUN_0048b367(EEComplexUnit *unit)
{
    GE2DPoint place;
    U2DPoint<S32> tile;
    EEUnitGoal *goal = unit->mUnknown1ec;
    EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);
    EEUnitClass *itsClass = unit->GetClass();
    EEUCBasicCitizen *unitClass = dynamic_cast<EEUCBasicCitizen *>(itsClass);
    EEComputerPlayer *player = mCivilization->mPlayer;
    EESelectedGroup *selection = player->mSelection;
    S32 distance = player->mDropOffDistance;
    S32 most = distance * distance;
    bool result = false;

    if (selection != NULL && selection->FUN_0055d82a() > 0)
        selection->FUN_005f6dfc();
    if (player->mBuildsAndRepairs && mIsActive && player->FUN_00555710(kSettlement, 32, NULL)) {
        EEUnit *resource = gather->GetResourceTarget();
        EEComplexUnit *storage = gather->GetStorageTarget();

        if (resource != NULL && (storage == NULL || storage->FUN_00489d06(resource) > most)) {
            result = gather->FUN_00610d72(unit) == NULL;
            if (result) {
                EEComplexUnit *other = unitClass->FUN_005ff597(unit, true);

                if (other == NULL || other->FUN_00489d06(resource) > most
                    || (unit->GetClass()->mClassType == kClassCitizen
#ifdef PORT
                        && !DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(unit), DAT_00917bc8.FUN_0041e111(other), player))) {
#else
                        && DAT_00917bc8.FUN_0041e111(unit) != DAT_00917bc8.FUN_0041e111(other))) {
#endif
                    result = !FUN_0048c748(resource->mResource);
                    if (result && resource->mResource == kWood) {
                        EEAIForest *forest = DAT_00917bc8.FUN_0042c4d5(resource);

                        if (forest == NULL || forest->mTiles.Size() < 5)
                            result = false;
                    }
                    if (result) {
                        result = resource->GetClass()->mFamily != kFamilyAnimal;
                        if (result) {
                            if (resource->mResource != kWood && resource->GetClass()->mFamily != kFamilyAnimal) {
                                EECPResourceCenter *area = player->FUN_0043143d(resource);

                                if (area != NULL && area->FUN_004874f6(kSettlement, tile))
                                    result = tile.DistanceToSquared(resource->GetTilePoint()) <= most;
                                else
                                    result = false;
                            } else {
                                result = unitClass->FUN_005fed5a(unit, kSettlement, place);
                                if (result) {
                                    tile.SetXY(UMFloor(place.GetX()), UMFloor(place.GetY()));
                                    result = tile.DistanceToSquared(resource->GetTilePoint()) <= most;
                                }
                            }
                            if (result) {
                                result = !mCivilization->mBuild->FUN_0046528a(tile.GetX(), tile.GetY(), distance * 0.75f);
                                if (result) {
                                    EEUnit *building = FUN_0062ef8a(player, kSettlement, tile.GetX(), tile.GetY());

                                    unit->FUN_005f05bd(new EEUGBuildRepair(player, building, false), true, 0);
                                    unit->FUN_005efcf0(kStateMoveToRepairSite);
                                    unit->GetClass()->FUN_0061ad41(unit);
                                }
                            }
                        }
                    }
                } else {
                    result = false;
                }
            }
        }
    }
    return result;
}

void EECPResourceManager::FUN_0048b662(EEComplexUnit *unit)
{
    for (U32 i = 0; i < kResourceCount; i++) {
        std::deque<EEComplexUnit *>::iterator at;

        at = std::find(mGatherers[i].begin(), mGatherers[i].end(), unit);

        if (at != mGatherers[i].end()) {
            mGatherers[i].erase(at);
            unit->FUN_004fcad3();
        }
    }
}

void EECPResourceManager::FUN_0048b6e8(S32 resource, U32 amount)
{
    if (amount > 0)
        mNeeded[resource] -= amount;
}

void EECPResourceManager::FUN_0048b705()
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEComplexUnit *>::iterator at;

    mCivilization->mUnits->FUN_0048f725(citizens);
    for (at = citizens.begin(); at != citizens.end(); ++at)
        if ((*at)->IsIdle() && (*at)->mCitizenBuildQueue.size() == 0) {
            FUN_0048b662(*at);
            FUN_0048a4ec(*at, 0);
        }
}

void EECPResourceManager::FUN_0048b778()
{
    U2DPoint<S32> start;
    UString text;
    EEPlayer *world = EEWorld::DAT_00918300.GetPlayer(0);
    EEUnit *unit;
    U32 i;
    U32 count;

    SPEND(16, mForests.size());
    mForests.clear();
    for (i = 0; i < DAT_00917bc8.GetForestCount(); i++) {
        EEAIForest *area = DAT_00917bc8.GetForest(i);

        if (area != NULL)
            {
            U16 number = area->mNumber;

            mForests.push_back(number);
        }
    }
    mCivilization->mBuild->GetStart(start);
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap)
        std::sort(mForests.begin(), mForests.end(), NearestAreaSorter(start));
    for (i = 0, count = mAnimals.size(); i < count; i++)
        mAnimals[i]->FUN_004fcad3();
    mAnimals.clear();
    for (i = 0, count = mFish.size(); i < count; i++)
        mFish[i]->FUN_004fcad3();
    mFish.clear();
    for (unit = (EEUnit *)world->mFirstUnit; unit != NULL; unit = (EEUnit *)unit->mNext)
        if (unit->mHitPoints > 0 && unit->mResource == kFood && unit->mResourceAmount > 0
            && unit->mUpgrade->mAttack == 0.0f) {
            if (unit->GetClass()->mFamily == kFamilyAnimal) {
                unit->Reference();
                mAnimals.push_back(unit->GetComplexUnit());
            } else if (unit->GetClass()->mFamily == kFamilyFish) {
                unit->Reference();
                mFish.push_back(unit);
            }
        }
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap)
        std::sort(mAnimals.begin(), mAnimals.end(), NearestResourceSorter(start));
}

void EECPResourceManager::FUN_0048b9e9(EETechTreeNode *technology, S32 count)
{
    EEComputerPlayer *player = mCivilization->mPlayer;

    for (S32 i = kFood; i < kCostCount; i++) {
        S32 cost = technology->mData->mCosts[i];

        cost = player->FUN_004a0229(cost);
        if (cost > 0)
            FUN_0048c595(i, cost * count);
    }
}

void EECPResourceManager::FUN_0048ba3b(U32 count, bool isNear, std::vector<EEUnit *> &animals)
{
    S32 distance = mCivilization->mPlayer->mDropOffDistance;
    S32 most;
    U32 found;
    U32 i;

    animals.clear();
    if (isNear)
        most = distance * distance * 4;
    else
        most = distance * distance * 9 * 4;

    U2DPoint<S32> start = mCivilization->mBuild->GetStart();
    bool hasStart;

    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap)
        hasStart = true;
    else
        hasStart = false;

    for (found = 0, i = 0; found < count && i < mAnimals.size(); i++) {
        EEUnit *animal = mAnimals[i];
        bool isHere;

        if (hasStart) {
            U16 home = DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY());

#ifdef PORT
            isHere = DAT_00917bc8.AreJoined(home, DAT_00917bc8.FUN_00412f4c(animal->GetTileX(), animal->GetTileY()),
                                            mCivilization->mPlayer);
#else
            isHere = home == DAT_00917bc8.FUN_00412f4c(animal->GetTileX(), animal->GetTileY());
#endif
        } else {
            isHere = true;
        }

        if (isHere && animal->mIsValid && animal->mResourceAmount > 0 && animal->mHitPoints > 0) {
            bool isSafe = !mCivilization->mBuild->GetIsDangerous(animal);

            if (isSafe) {
                EEComplexUnit *building = FUN_0048c4d0(animal);

                if (building != NULL && building->FUN_00406d5e((EEComplexUnit *)animal) < most) {
                    EEUnit *item = animal;

                    animals.push_back(item);
                    found++;
                }
            }
        }
    }
}

EEUnit *EECPResourceManager::FUN_0048bba8(bool hasDropOff, bool isNear, EEUnit *citizen)
{
    U2DPoint<S32> tile;
    U2DPoint<S32> start;
    EEComputerPlayer *player = mCivilization->mPlayer;
    EEUnit *result = NULL;
#ifdef PORT
    U32 most = mCivilization->mPlayer->mMostGatherers;          // a power changes it
#else
    U32 most = DAT_00917bb0.GetField_10(kGatherersEach);
#endif
    S32 distance = mCivilization->mPlayer->mDropOffDistance;
    S32 farthest;

    start = mCivilization->mBuild->GetStart();
    if (isNear)
        farthest = distance * distance * 4;
    else
        farthest = distance * distance * 9 * 4;
    if (!isNear || (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap))
        for (U32 i = 0; i < player->FUN_0046bf56(); i++) {
            EECPResourceCenter *area = player->FUN_0043142d(i);
            EEUnit *food = area->FUN_004886f2(kFood);

            if (food != NULL && food->GetClass()->mIndex == kForage) {
                if (citizen != NULL) {
                    U2DPoint<S32> to = food->GetTilePoint();
                    U2DPoint<S32> from = citizen->GetTilePoint();
                    if (DAT_00917bc8.FUN_00425f9f(to, 2) == DAT_00917bc8.FUN_00425f9f(from, 2))
                        ;
                    else
                        continue;
                } else {
                    U16 home = DAT_00917bc8.FUN_00412f4c(start.GetX(), start.GetY());

#ifdef PORT
                    if (!DAT_00917bc8.AreJoined(home, DAT_00917bc8.FUN_00412f4c(food->GetTileX(), food->GetTileY()), player))
#else
                    if (home != DAT_00917bc8.FUN_00412f4c(food->GetTileX(), food->GetTileY()))
#endif
                        continue;
                }
                if (!food->mTile->FUN_00404a8a(player))
#ifdef PORT
                    continue;
#else
                    break;
#endif
                if (EEWorld::DAT_00918300.FUN_0052e5f7(food) < most) {
                    tile.SetXY(food->GetTileX(), food->GetTileY());
                    if (food->mResourceAmount > 0 && food->mTile->mTerrainType != 1
                        && (!hasDropOff || area->mDropOff != NULL)
                        && !mCivilization->mBuild->GetIsDangerous(food)
                        && tile.DistanceToSquared(start) < farthest) {
                        result = food;
                        break;
                    }
                }
            }
        }
    return result;
}

EEUnit *EECPResourceManager::FUN_0048bd93(EEUnit *dock)
{
    std::vector<EEUnit *> docks;
    S32 x = dock->GetTileX();
    S32 y = dock->GetTileY();
    EEUnit *result = NULL;
#ifdef PORT
    U32 most = mCivilization->mPlayer->mMostGatherers;          // a power changes it
#else
    U32 most = DAT_00917bb0.GetField_10(kGatherersEach);
#endif
    U32 i;
    U32 count;

    std::sort(mFish.begin(), mFish.end(), NearestDockSorter(y, x));
    FUN_006363cd(kSetDocks, mCivilization->mPlayer->mPlayerNumber, docks);
    for (i = 0, count = mFish.size(); i < count && result == NULL; i++) {
        EEUnit *fish = mFish[i];

        if (fish->mResourceAmount > 0 && EEWorld::DAT_00918300.FUN_0052e5f7(fish) < most) {
            std::vector<EEUnit *>::iterator found =
                std::find_if(docks.begin(), docks.end(), IsWithinDistance(fish->FUN_00409823(), 64.0f));

            if (found == docks.end())
                result = fish;
        }
    }
    if (result == NULL)
        for (i = 0, count = mFish.size(); i < count && result == NULL; i++) {
            EEUnit *fish = mFish[i];

            if (fish->mResourceAmount > 0 && EEWorld::DAT_00918300.FUN_0052e5f7(fish) < most)
                result = fish;
        }
    return result;
}

void EECPResourceManager::FUN_0048bf4f(U32 count, std::vector<EEUnit *> &farms)
{
    std::deque<EEComplexUnit *>::iterator at;
    std::deque<EEComplexUnit *> *all;
    S32 found = 0;

    farms.clear();
#ifdef PORT
    all = mCivilization->mUnits->FUN_0048f8af(mCivilization->GetFarmClass());
#else
    all = mCivilization->mUnits->FUN_0048f8af(kFarm);
#endif
    if (all != NULL)
        for (at = all->begin(); at != all->end() && found < (S32)count; ++at) {
            EEUnit *farm = *at;

            if (!farm->GetComplexUnit()->mUnknown340) {
                farms.push_back(farm);
                found++;
            }
        }
}

void EECPResourceManager::FUN_0048bfd0(U32 count, std::vector<EEUnit *> &farms)
{
    std::deque<EEComplexUnit *>::iterator at;
    std::deque<EEComplexUnit *> *all;
    S32 found = 0;

    farms.clear();
    all = mCivilization->mUnits->FUN_0048f8af(kFarm);
    if (all != NULL)
        for (at = all->begin(); at != all->end() && found < (S32)count; ++at) {
            EEUnit *farm = *at;

            if (farm->GetComplexUnit()->mUnknown340 && EEWorld::DAT_00918300.FUN_0052e5f7(farm) == 0) {
                farms.push_back(farm);
                found++;
            }
        }
}

EEUnit *EECPResourceManager::FUN_0048c060(S32 count, EEUnit *citizen)
{
    SPEND(24, mForests.size());
    U2DPoint<S32> tile;
    U2DPoint<S32> start;
    EEUnit *result = NULL;
    U32 i;
    U32 areas;

    mCivilization->mBuild->GetStart(start);
    if (start.GetX() != kOffTheMap && start.GetY() != kOffTheMap)
        for (i = 0, areas = mForests.size(); i < areas && result == NULL; i++) {
            EEAIForest *area = DAT_00917bc8.GetForest(mForests[i]);
            RTSTileUnit *link;

            if (area == NULL)
                continue;
            if (citizen != NULL) {
                U16 around = area->mContinent;

#ifdef PORT
                if (!DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(citizen), around, mCivilization->mPlayer))
#else
                if (DAT_00917bc8.FUN_0041e111(citizen) != around)
#endif
                    continue;
            }
            if (area->mTiles.Size() == 1 && count < 8) {
                tile = area->FUN_00411423(start);

                RTSTile *place = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tile.GetX(), tile.GetY());

                if (place != NULL)
                    for (link = place->mFirstUnit; link != NULL && result == NULL; link = link->mNext) {
                        EEUnit *tree = (EEUnit *)link->mUnit;

                        if (tree != NULL && tree->GetClass()->mField_198 == kWood)
                            result = tree;
                    }
                if (result != NULL)
                    continue;
            }
            if (area->mTiles.Size() > 1) {
                tile = area->FUN_00411423(start);

                RTSTile *place = EEWorld::DAT_00918300.GetMap()->FUN_0040dd00(tile);

                if (place != NULL)
                    for (link = place->mFirstUnit; link != NULL && result == NULL; link = link->mNext) {
                        EEUnit *tree = (EEUnit *)link->mUnit;

                        if (tree != NULL && tree->GetClass()->mField_198 == kWood)
                            result = tree;
                    }
            }
        }
    return result;
}

EEUnit *EECPResourceManager::FUN_0048c204(U32 resource, EEUnit *citizen, bool isFarthest)
{
    U2DPoint<S32> nearest;
    EEComputerPlayer *player = mCivilization->mPlayer;
    EECPBuildManager *build = mCivilization->mBuild;
    EEUnit *result = NULL;
#ifdef PORT
    U32 most = mCivilization->mPlayer->mMostGatherers;          // a power changes it
#else
    U32 most = DAT_00917bb0.GetField_10(kGatherersEach);
#endif
    U32 count = player->FUN_0046bf56();

    if (count > 0) {
        U32 i = isFarthest ? count - 1 : 0;

        for (;;) {
            EECPResourceCenter *area = player->FUN_0043142d(i);

            if (area != NULL && area->mIsOwn) {
                EEUnit *found = area->FUN_004886f2(resource);

                if (found != NULL && found->mTile->FUN_00404a8a(player)) {
                    if (HasRoom(found, most) && found->mResourceAmount > 0 && found->mTile->mTerrainType != 1) {
                        bool isSafe = !build->GetIsDangerous(found);

                        if (isSafe) {
                            for (U32 j = 0; j < EEWorld::DAT_00918300.mPlayerCount && isSafe; j++) {
                                EEPlayer *other = EEWorld::DAT_00918300.GetPlayer(j);

                                if (other != player && other->mIsEnemy[player->mPlayerNumber] == 0) {
                                    EETown *town = other->FUN_005563f1(found->GetTilePoint(), true);

                                    if (town != NULL) {
                                        nearest = town->FUN_004113e2(found->GetTilePoint());
                                        isSafe = (KEPT)nearest.DistanceToSquared(found->GetTilePoint()) > 100.0f;
                                    }
                                }
                            }
                            if (isSafe) {
                                if (citizen == NULL) {
                                    result = found;
                                    break;
                                }

                                U16 its = DAT_00917bc8.FUN_00425f9f(found->GetTilePoint(), 2);

#ifdef PORT
                                if (its == DAT_00917bc8.FUN_00425f9f(citizen->GetTilePoint(), 2)
                                    || (IsConquest() && DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(found),
                                                                               DAT_00917bc8.FUN_0041e111(citizen), player))) {
#else
                                if (its == DAT_00917bc8.FUN_00425f9f(citizen->GetTilePoint(), 2)) {
#endif
                                    result = found;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (isFarthest) {
                if (i == 0)
                    break;
                i--;
            } else {
                i++;
                if (i == count)
                    break;
            }
        }
    }
    return result;
}

EEComplexUnit *EECPResourceManager::FUN_0048c424(EEUnit *unit)
{
    std::vector<EEUnit *> docks;
    EEComplexUnit *result = NULL;

    FUN_006363cd(kSetDocks, mCivilization->mPlayer->mPlayerNumber, docks);
    if (docks.size() > 0) {
        std::sort(docks.begin(), docks.end(), NearestDockSorter(unit->FUN_00409823()));
        result = docks.front()->GetComplexUnit();
    }
    return result;
}

EEComplexUnit *EECPResourceManager::FUN_0048c4d0(EEUnit *unit)
{
    std::vector<EEUnit *> buildings;
    EEComplexUnit *result = NULL;
    U32 player = mCivilization->mPlayer->mPlayerNumber;

    FUN_006363cd(kSetSettlements, player, buildings);
    FUN_006363cd(kSetTownCenters, player, buildings);
    FUN_006363cd(kSetCapitols, player, buildings);
    if (buildings.size() > 0) {
        std::sort(buildings.begin(), buildings.end(), NearestDockSorter(unit->FUN_00409823()));
        result = buildings.front()->GetComplexUnit();
    }
    return result;
}

void EECPResourceManager::FUN_0048c595(S32 resource, U32 amount)
{
    if (amount > 0)
        mNeeded[resource] += amount;
}

#define READ(field) \
    if (result == keseOK) \
    result = file.Read(field)
#define WRITE(field) \
    if (result == keseOK) \
    result = file.Write(field)

S32 EECPResourceManager::FUN_0048c5b2(U32 major, U32 minor, FSFile &file)
{
    S32 result = keseOK;
    U32 i;

    for (i = 0; i < kResourceCount && result == keseOK; i++) {
        U32 count;

        result = file.Read(count);
        if (result == keseOK) {
            mStorages[i].clear();
            for (U32 j = 0; j < count && result == keseOK; j++) {
                U32 unitClass;

                result = file.Read(unitClass);
                if (result == keseOK)
                    mStorages[i].push_back(unitClass);
            }
        }
    }
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Read(mNeeded[i]);
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Read(mWanted[i]);
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Read(mUnknown180[i]);
    READ(mHasStarted);
    READ(mIsActive);
    READ(mUnknown170);
    READ(mBalanceTime);
    READ(mGatherTime);
    READ(mCleanTime);
    return result;
}

bool EECPResourceManager::FUN_0048c748(U32 resource)
{
    return mCivilization->mBuild->FUN_00465640(kSettlement);
}

void EECPResourceManager::FUN_0048c75b()
{
    FUN_0048b778();
}

void EECPResourceManager::FUN_0048c760(std::vector<EEReplacedUnit> &units)
{
    std::vector<EEReplacedUnit>::iterator at;
    EEComputerPlayer *player = mCivilization->mPlayer;

    for (at = units.begin(); at != units.end(); ++at) {
        EEComplexUnit *from = (*at).mFrom;
        EEComplexUnit *to = (*at).mTo;

        if (from != NULL
            && (from->GetClass()->mClassType == kClassCitizen || from->GetClass()->mClassType == kClassFishingBoat)
            && from->mPlayer == player)
            FUN_0048b662(from);
        // the player of the one before, though that may be NULL
        if (to != NULL
            && (to->GetClass()->mClassType == kClassCitizen || to->GetClass()->mClassType == kClassFishingBoat)
#ifdef PORT
            && (from != NULL ? from : to)->mPlayer == player) {
#else
            && from->mPlayer == player) {
#endif
            EEUnitGoal *goal = to->mUnknown1ec;
            EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);

            if (gather != NULL && gather->GetResourceTarget() != NULL)
                FUN_0048a4ec(to, gather->GetResourceTarget()->mResource);
        }
    }
}

void EECPResourceManager::FUN_0048c81c(EEComplexUnit *unit, EEUnit *resource, EEComplexUnit *storage)
{
#ifdef PORT
    bool isSent = DAT_00917bc8.AreJoined(DAT_00917bc8.FUN_0041e111(unit), DAT_00917bc8.FUN_0041e111(resource), unit->GetPlayer());
#else
    bool isSent = DAT_00917bc8.FUN_0041e111(unit) == DAT_00917bc8.FUN_0041e111(resource);
#endif
    EEUGGather *gather;

    if (isSent) {
        if (unit->IsIdle()) {
            if (resource->mResource != unit->mResource && unit->mResourceAmount != 0)
                unit->mResourceAmount = 0;
            gather = new EEUGGather(resource, storage, true);
            unit->FUN_005e9664(0);
            unit->FUN_005f05bd(gather, false, 0);
        } else if (unit->FUN_005ecab9()) {
            gather = (EEUGGather *)unit->mUnknown1ec;
            if (unit->mResourceAmount != 0)
                unit->mResourceAmount = 0;
            unit->FUN_005f007a(NULL);
            gather->FUN_0061133c(resource);
            gather->FUN_0061135d(storage);
        } else {
            EEUnitGoal *goal = unit->mUnknown1ec;

            gather = dynamic_cast<EEUGGather *>(goal);
            if (gather != NULL) {
                if (resource->mResource != unit->mResource && unit->mResourceAmount != 0)
                    unit->mResourceAmount = 0;
                unit->FUN_005f007a(NULL);
                gather->FUN_0061133c(resource);
                gather->FUN_0061135d(storage);
            } else {
                isSent = false;
            }
        }
        if (isSent) {
            if (unit->mResource != resource->mResource)
                unit->mResource = resource->mResource;
            unit->FUN_005efcf0(kStateMoveToWaitingArea);
            unit->GetClass()->FUN_0061ad41(unit);
            FUN_0048b662(unit);
            FUN_0048a4ec(unit, resource->mResource);
        }
    }
}

void EECPResourceManager::FUN_0048c95a()
{
    for (U32 i = 0; i < kResourceCount; i++) {
        mUnknown180[i] = false;
        mWanted[i] = 0;
    }
}

S32 EECPResourceManager::FUN_0048c977(U32 major, U32 minor)
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEComplexUnit *> unused;
    U32 now = gPhysicsThread->mTime;
    U32 i;
    U32 count;

    mCivilization->mUnits->FUN_0048f725(citizens);
    for (i = 0, count = citizens.size(); i < count; i++) {
        EEComplexUnit *citizen = citizens[i];
        EEUnitGoal *goal = citizen->mUnknown1ec;
        EEUGGather *gather = dynamic_cast<EEUGGather *>(goal);

        if (gather != NULL && gather->GetResourceTarget() != NULL)
            FUN_0048a4ec(citizen, gather->GetResourceTarget()->mResource);
    }
    mHasStarted = false;
    mUnknown170 += now;
    mBalanceTime += now;
    mGatherTime += now;
    mCleanTime += now;
    return keseOK;
}

S32 EECPResourceManager::FUN_0048ca54(U32 major, U32 minor, FSFile &file)
{
    S32 result = keseOK;
    U32 now = gPhysicsThread->mTime;
    U32 i;

    for (i = 0; i < kResourceCount && result == keseOK; i++) {
        U32 count = mStorages[i].size();

        result = file.Write(count);
        if (result == keseOK)
            for (U32 j = 0; j < count && result == keseOK; j++)
                result = file.Write(mStorages[i][j]);
    }
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Write(mNeeded[i]);
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Write(mWanted[i]);
    if (result == keseOK)
        for (i = 0; i < kResourceCount && result == keseOK; i++)
            result = file.Write(mUnknown180[i]);
    WRITE(mHasStarted);
    WRITE(mIsActive);
    if (result == keseOK) {
        U32 time = mUnknown170 - now;

        result = file.Write(time);
    }
    if (result == keseOK) {
        U32 time = mBalanceTime - now;

        result = file.Write(time);
    }
    if (result == keseOK) {
        U32 time = mGatherTime - now;

        result = file.Write(time);
    }
    if (result == keseOK) {
        U32 time = mCleanTime - now;

        result = file.Write(time);
    }
    return result;
}

bool EECPResourceManager::FUN_0048cc10(std::vector<EEComplexUnit *> &citizens, EEComplexUnit *transport,
                                       EEUnit *resource)
{
    std::vector<EEComplexUnit *> passengers;
    std::vector<U2DPoint<S32> > unused;         // of a type with a destructor; nothing else shows
    U2DPoint<S32> to;

    to.SetXY(resource->GetTileX(), resource->GetTileY());

    EEUGUnloadTransport *unload = new EEUGUnloadTransport(transport, to.GetX(), to.GetY(), true);

    if (unload != NULL) {
        if (unload->FUN_00615cbc()) {
            transport->FUN_005e9664(0);
            transport->FUN_005f05bd(unload, false, 0);

            S32 room = transport->GetClass()->mField_1b0;

            room /= citizens[0]->GetClass()->mField_1ac;

            passengers.assign(citizens.begin(), room > citizens.size() ? citizens.end() : citizens.begin() + room);

            EEUGLoadTransport *load = new EEUGLoadTransport(transport, passengers, true);

            transport->FUN_005f05bd(load, true, 0);
            transport->FUN_005efcf0(kStatePrepareToMove);
            transport->GetClass()->FUN_0061ad41(transport);

            EEUGGather *gather = new EEUGGather(resource, NULL, true);

            SPEND(8, passengers.size());
            for (U32 i = 0, count = passengers.size(); i < count; i++) {
                passengers[i]->FUN_005e9664(0);
                passengers[i]->FUN_005f05bd(gather->FUN_0060a9cf(), false, 0);
                passengers[i]->FUN_005f05bd(load->FUN_0060a9cf(), true, 0);
                passengers[i]->FUN_005efcf0(kStatePrepareToMove);
                passengers[i]->GetClass()->FUN_0061ad41(passengers[i]);
            }
            delete gather;
        } else {
            delete unload;
        }
    }
    return true;
}

void EECPResourceManager::FUN_0048ce8f(EEComplexUnit *transport)
{
    std::vector<EEComplexUnit *> citizens;
    std::vector<EEComplexUnit *>::iterator at;
    EEUnitGoal *goal = transport->mUnknown1ec;
    EEUGLoadTransport *load = dynamic_cast<EEUGLoadTransport *>(goal);
    EEUGUnloadTransport *unload = dynamic_cast<EEUGUnloadTransport *>(goal);
    bool isFound = false;

    if (load == NULL && unload == NULL) {
        // the same goal once more
        goal = transport->mUnknown1ec;
        load = dynamic_cast<EEUGLoadTransport *>(goal);
        unload = dynamic_cast<EEUGUnloadTransport *>(goal);
    }
    if (load != NULL) {
        if ((S32)load->mLoadableUnits.FUN_0040dd91() > 0) {
            mCivilization->mUnits->FUN_0048f725(citizens);
            for (at = citizens.begin(); at != citizens.end(); ++at) if (load->HasUnit(*at)) {
                    (*at)->FUN_005e9664(0);
                    (*at)->FUN_005efcf0(kStateIdle);
                    (*at)->GetClass()->FUN_0061ad41(*at);
                    isFound = true;
                }
            if (isFound) {
                if (transport->FUN_0042e347() > 0 && load->FUN_0062871e(transport, kTriggerHaveReachedRendezvousPoint))
                    {
                    U2DPoint<S32> tile = load->mContainerRendezvousTile;

                    transport->FUN_005eeae8(tile.GetX(), tile.GetY(), true);
                }
                transport->FUN_005e9664(0);
            }
        }
    } else if (unload != NULL) {
        if (transport->FUN_0042e347() > 0 && transport->mUnknown341) {
            const U2DPoint<S32> &tile = unload->GetUnloadTile();
            EEUGUnloadTransport *again = new EEUGUnloadTransport(transport, tile.GetX(), tile.GetY(), true);

            if (again->FUN_00615cbc())
                transport->FUN_004412d4(again, 0);
        }
    }
}

void EECPResourceManager::FUN_0048d050(EETechTreeNode *technology, S32 count)
{
    EEComputerPlayer *player = mCivilization->mPlayer;

    for (S32 i = kFood; i < kCostCount; i++) {
        S32 cost = technology->mData->mCosts[i];

        cost = player->FUN_004a0229(cost);
        if (cost > 0)
            FUN_0048b6e8(i, cost * count);
    }
}

bool EECPResourceManager::FUN_0048d0a2()
{
    std::vector<EEUnit *> resources;
    SPEND(4, resources.size());
    EEComputerPlayer *player = mCivilization->mPlayer;
    S32 gatherers = 0;
    S32 needed = 0;
    S32 least = 100000;
#ifdef PORT
    U32 most = mCivilization->mPlayer->mMostGatherers;          // a power changes it
#else
    U32 most = DAT_00917bb0.GetField_10(kGatherersEach);
#endif
    U32 deposits = 0;
    bool result = false;
    U32 i;

    for (i = kFood; i < kResourceCount; i++)
        if (least >= mNeeded[i])
            least = mNeeded[i];
    if (least < 0)
        for (i = kFood; i < kResourceCount; i++)
            if (mNeeded[i] != 0)
                mNeeded[i] -= least;
    for (i = kFood; i < kResourceCount; i++) {
        gatherers += mGatherers[i].size();
        needed += mNeeded[i];
    }
    gatherers += mGatherers[0].size();
    if (gatherers > 0 && needed > 0)
        for (i = kFood; i < kResourceCount; i++) {
            S32 itsNeed = mNeeded[i];

            if (itsNeed >= 0) {
                float share = (KEPT)itsNeed / needed * gatherers;
                U32 wanted = URound(share);

#ifdef PORT
                // nobody works for food any more when the farms are robotic. The original asks for the Space Age alone (aoc:00491b78),
                // but whoever starts in it is six technologies away from them, which cost food.
                if (i == kFood && mCivilization->GetFarmClass() == kRoboticFarm)
                    wanted = itsNeed = 0;
#endif
                if (i != kFood && i != kWood) {
#ifdef PORT
                    if (IsFixed(kFixDepositsAreCountedByKind))
                        deposits = 0;
#endif
                    for (U32 j = 0; j < player->FUN_0046bf56(); j++) {
                        resources = player->FUN_0043142d(j)->mResources;
                        for (U32 k = 0, count = resources.size(); k < count; k++)
                            if (resources.begin()[k]->mResource == i)
                                deposits++;
                    }
                    if (wanted > deposits * most)
                        wanted = deposits * most;
                }
                if (itsNeed > 0 && wanted <= 1)
                    wanted = 1;
                if (wanted != mWanted[i]) {
                    mWanted[i] = wanted;
                    result = true;
                }
            } else {
                mWanted[i] = 0;
                if (mGatherers[i].size() > 0)
                    result = true;
            }
        }
    return result;
}

void EECPResourceManager::FUN_0048d263(U32 time)
{
    U32 i;
    EEComputerPlayer *player = mCivilization->mPlayer;

    if (!mHasStarted) {
        for (i = 0; i < kUnitClassCount; i++) {
            EEUnitClass *unitClass = EEUnitClass::DAT_009418a0[i];

            if (unitClass != NULL
                && (unitClass->FUN_00404aee() || unitClass->mIndex == kDock || unitClass->mIndex == kNavalYard))
                mStorages[unitClass->mField_198].push_back(i);
        }
        FUN_0048b778();
        mBoatTime = time + 30000;
        mUnknown170 = time + 20000;
        mBalanceTime = time + 5000;
        mGatherTime = time + 10000;
        mCleanTime = time + 15000;
        mHasStarted = true;
    }
#ifdef PORT
    if (player->mGathers && player->PlaysFair()) {
        FairGather(*mCivilization, time);
    } else
#endif
    if (player->mGathers) {
        if (time >= mBalanceTime) {
            if (mBalanceTime > 0)
                FUN_0048d0a2();
            mBalanceTime = time + 5000;
        }
        if (time >= mGatherTime) {
            if (mGatherTime > 0)
                FUN_0048a554();
            mGatherTime = time + 10000;
        }
        if (!player->mUnknown465 && player->mExplores && time >= mCleanTime) {
            std::vector<EEUnit *>::iterator at;
            std::vector<EEComplexUnit *>::iterator animal;

            for (U32 i = kFood; i < kResourceCount; i++)
                mUnknown180[i] = false;
            for (animal = mAnimals.begin(); animal != mAnimals.end();)
                if ((*animal)->mIsValid && (*animal)->mResourceAmount != 0) {
                    ++animal;
                } else {
                    (*animal)->FUN_004fcad3();
                    animal = mAnimals.erase(animal);
                }
            for (at = mFish.begin(); at != mFish.end();)
                if ((*at)->mIsValid && (*at)->mResourceAmount != 0) {
                    ++at;
                } else {
                    (*at)->FUN_004fcad3();
                    at = mFish.erase(at);
                }
            FUN_0048b705();
            mCleanTime = time + 15000;
        }
    }
}
