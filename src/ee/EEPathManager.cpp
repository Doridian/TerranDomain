#include "EEPathManager.h"

#include "../common/Spend.h"
#include "../lle/UFloat.h"
#include "EEAIAStarBoundedPathGoal.h"
#include "EEAIAStarGraphMachine.h"
#include "EEAIAStarMachine.h"
#include "EEAIAStarPathGraphGoal.h"
#include "EEAIAStarPathfindingGoal.h"
#include "EEAIContinentManager.h"
#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EEAutoPathRequest.h"
#include "EEComplexUnit.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUGAttackUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "../common/Fixes.h"

#include <algorithm>

const S32 kStepsPerTick = 32;                       // of all searches of a kind together (our names)
const S32 kMostBoundedSteps = 200;
#ifdef PORT
// In nodes, never in time: every machine has to find the same
const S32 kStepsAtOnce = 8192;                      // in a tick, of all ways that are found at once
const S32 kStepsOfAWay = 4096;                      // of one of them: what needs more is led by the graph
const S32 kStepsOfTheQueue = 1024;                  // in a tick, for each queue
const S32 kStepsOfATurn = 256;
const S32 kLongestLine = 24;                        // tiles that are made straight at a time
#endif

// (our names) Which search a unit's way takes, and whether ships keep clear of each other in it
#ifdef PORT
#define SEARCH_OF(unit) \
    (CAN_ENTER(unit, 1) ? kSearchWater : ((unit)->mClass->mTerrain & kUnitInSpace) != 0 ? kSearchSpace : kSearchLand)
#define IS_FOR_SHIPS(id) ((id) == kSearchWater || (id) == kSearchSpace)
#else
#define SEARCH_OF(unit) (CAN_ENTER(unit, 1) ? kSearchWater : kSearchLand)
#define IS_FOR_SHIPS(id) ((id) == kSearchWater)
#endif

// Moves a place outside the map onto it
inline void EEPathManager::FUN_004a668a(EEMap *map, U2DPoint<S32> &place)
{
    if (map->FUN_0040dd00(place) == NULL) {
        S32 x = 0;
        S32 y = 0;
        map->FUN_005185ca(GE3DPoint(place.GetX() + 0.5f, place.GetY() + 0.5f, 0.0f), x, y);
        place.SetXY(x, y);
    }
}

void EEPathManagerNode::FUN_004a0989()
{
    if (mRequest != NULL) {
        mRequest->Dereference();
        mRequest = NULL;
    }
}

void EEPathManagerNode::FUN_004a099f()
{
    if (mUnit != NULL)
        mUnit->FUN_004fcad3();
    mUnit = NULL;
}

void EEPathManagerNode::FUN_004a09b4(EEComplexUnit *unit)
{
    FUN_004a099f();
    mUnit = unit;
    if (unit != NULL)
        unit->Reference();
}

void EEPathManagerNode::FUN_004a09ce(EEAutoPathRequest *request)
{
    FUN_004a0989();
    if (request != NULL) {
        mRequest = request;
        request->Reference();
    }
}

EEPathManager::EEPathManager()
    : mNextCount(0), mNextCheck(0), mUnknowncc(0), mNextRequest(0), mChangeTime(0), mIsChangePending(false)
{
#ifdef PORT
    mStepsLeft = kStepsAtOnce;
#endif
    mBoundedMachine = NULL;
    mUnknownc8 = 5;
}

EEPathManager::~EEPathManager()
{
    FUN_004a368e();
}

void EEPathManager::FUN_004a0b53(EEComplexUnit *unit, const U2DPoint<S32> &to)
{
    UnitDestination_004a41ab destination;
    destination.mUnit = unit->mUnitID;
    destination.mPlace = to;
    destination.mTime = gPhysicsThread->GetTime();
    mDestinations.push_front(destination);
}

void EEPathManager::FUN_004a0b92()
{
    while (mFreeMachines.size() != 0) {
        TileMachine *machine = mFreeMachines.back();
        machine->FUN_004a431b();
        mFreeMachines.pop_back();
        delete machine;
    }
    while (mFreeGraphMachines.size() != 0) {
        GraphMachine *machine = mFreeGraphMachines.back();
        machine->FUN_004a441d();
        mFreeGraphMachines.pop_back();
        delete machine;
    }
}

void EEPathManager::FUN_004a0c11()
{
    while (mSearches.size() != 0) {
        EEPathManagerNode *node = mSearches.front();
        FUN_004a3414(node->mMachine);
        FUN_004a3476(node);
        mSearches.pop_front();
    }
    while (mGraphSearches.size() != 0) {
        EEPathManagerNode *node = mGraphSearches.front();
        FUN_004a33bb((GraphMachine *)node->mGraphMachine);
        FUN_004a3476(node);
        mGraphSearches.pop_front();
    }
}

void EEPathManager::FUN_004a0c9c()
{
    std::map<U32, DestinationCounts *>::iterator i;
    for (i = mDestinationCounts.begin(); i != mDestinationCounts.end(); ++i)
        delete (*i).second;
    mDestinationCounts.clear();
}

void EEPathManager::FUN_004a0ce8(GraphMachine *machine, const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    std::deque<UnitDestination_004a41ab>::iterator last;
    EEAIPathSubSector *subSector = DAT_00917bc8.GetSubSectorAt(to);
    S32 distance = from.FUN_00489d4c(to);
    U32 since = gPhysicsThread != NULL ? gPhysicsThread->GetTime() : 0;
    if (since > 4000)
        since -= 4000;

    S32 steps;
    if (distance <= 15)
        steps = 250;
    else if (distance <= 80)
        steps = 75;
    else
        steps = distance <= 160 ? 90 : 110;
    if (!machine->GetGoal().mPassable.mIsPassable[subSector->mKind] && steps >= 40)
        steps = 40;

    EEComplexUnit *unit = machine->GetGoal().mUnit;
    if (unit != NULL && unit->GetPlayer()->mComputerPlayer != NULL && unit->mUnknown347) {
        for (last = mDestinations.begin(); last != mDestinations.end(); ++last) {
            if ((*last).mTime < since)
                break;
            U32 id = unit->mUnitID;
            if ((*last).mUnit == id) {
                const U2DPoint<S32> &place = (*last).mPlace;
                if (place.GetX() == to.GetX() && place.GetY() == to.GetY())
                    steps = 3;
                break;
            }
        }
    }
    machine->FUN_004a4463(distance * steps);
}

void EEPathManager::FUN_004a0e2f(EEAIAStarMachineBase *machine, EEComplexUnit *unit, const U2DPoint<S32> &from,
                                 const U2DPoint<S32> &to)
{
    EEAIContinent *continent = DAT_00917bc8.FUN_0042c4c2(from);
    EEAIContinent *goalContinent = DAT_00917bc8.FUN_0041c537(to.GetX(), to.GetY());
    S32 distance = from.FUN_00489d4c(to);
    bool isAmphibious = CAN_ENTER(unit, 0) && CAN_ENTER(unit, 1);
    S32 steps;
    if (distance <= 15)
        steps = 375;
    else {
        steps = 140;
        if (distance > 80)
            steps = 145;
    }
    if (!isAmphibious && continent != goalContinent && steps >= 40)
        steps = 40;
    machine->FUN_004a4387(distance * steps);
}

void EEPathManager::FUN_004a0ebc(EEMap *map)
{
    if (mBoundedMachine == NULL || mBoundedMachine->GetMap() != map) {
        if (mBoundedMachine != NULL) {
            mBoundedMachine->FUN_004a431b();
            delete mBoundedMachine;
        }
        mBoundedMachine = new BoundedMachine(kSearchBounded, map);
        mBoundedMachine->mNoCorners = true;
    }
}

void EEPathManager::FUN_004a0f1b(EEComplexUnit *unit)
{
    if (mGraphSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mGraphSearches.begin(); i != mGraphSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                EEPathManagerNode *node = *i;
                if (node != NULL) {
                    node->mGraphMachine->FUN_004a448c(-1);
                    node->mGraphMachine->FUN_004a505e();
#ifdef PORT
                    if (IsFixed(kFixWaysAreFoundAtOnce)) {
                        GraphMachine *machine = (GraphMachine *)node->mGraphMachine;
                        mGraphSearches.erase(i);
                        FUN_004a2a4c(node);
                        FUN_004a33bb(machine);
                        FUN_004a3476(node);
                        return;
                    }
#endif
                    FUN_004a2a4c(node);
                    FUN_004a3492(unit);
                }
                return;
            }
        }
    }
}

void EEPathManager::FUN_004a0f98(EEAutoPathRequest *request)
{
    if (mGraphSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mGraphSearches.begin(); i != mGraphSearches.end(); ++i) {
            if ((*i)->mRequest == request) {
                EEPathManagerNode *node = *i;
                if (node != NULL) {
                    node->mGraphMachine->FUN_004a448c(-1);
                    node->mGraphMachine->FUN_004a505e();
#ifdef PORT
                    if (IsFixed(kFixWaysAreFoundAtOnce)) {
                        GraphMachine *machine = (GraphMachine *)node->mGraphMachine;
                        mGraphSearches.erase(i);
                        FUN_004a2a4c(node);
                        FUN_004a33bb(machine);
                        FUN_004a3476(node);
                        return;
                    }
#endif
                    FUN_004a2a4c(node);
                    FUN_004a351e(request);
                }
                return;
            }
        }
    }
}

void EEPathManager::FUN_004a1015(EEComplexUnit *unit)
{
    if (mGraphSearches.size() != 0)
        FUN_004a0f1b(unit);
    EEPathManagerNode *node = FUN_004a1db8(unit);
    if (node != NULL) {
        node->mMachine->FUN_004a43b7(-1);
        node->mMachine->FUN_004a4fe1();
#ifdef PORT
        if (IsFixed(kFixWaysAreFoundAtOnce)) {
            EEAIAStarMachineBase *machine = node->mMachine;
            mSearches.erase(std::find(mSearches.begin(), mSearches.end(), node));
            FUN_004a327e(node);
            FUN_004a3414(machine);
            FUN_004a3476(node);
            return;
        }
#endif
        FUN_004a327e(node);
        FUN_004a35aa(unit, true);
    }
}

#define OOS "OUT OF SYNCH DUMP:"

// It casts the nodes to the machines that they have, which they aren't: it only ever
// says that it doesn't know them (docs/BUGS.md)
void EEPathManager::FUN_004a1065(FILE *file)
{
    fprintf(file, OOS " Pathfinding Information\n" OOS "----------------------------------\n");
    fprintf(file, OOS " Path SubSectors: %d\n", (U32)DAT_00917bc8.GetSubSectors().size());
    for (S32 i = DAT_00917bc8.GetSubSectors().size() - 1; i > 0; i--) {
        EEAIPathSubSector *subSector = DAT_00917bc8.GetSubSectors()[(U16)i];
        if (subSector != NULL)
            fprintf(file, OOS " PathSubSector[%d] with center point: %d,%d\n", subSector->mID, subSector->mCenter.GetX(),
                    subSector->mCenter.GetY());
    }
    fprintf(file, OOS " Paths In progress: %d\n", (U32)mSearches.size());
    U32 k;
    for (k = 0; k < mSearches.size(); k++) {
        TileMachine *machine = dynamic_cast<TileMachine *>(mSearches[k]);
        if (machine != NULL) {
            fprintf(file, OOS "\n");
            fprintf(file, OOS " Paths Queue[%d]: \n", k);
            fprintf(file, OOS " Path for Unit: %d to (%d,%d) has been queued %d time.\n",
                    mSearches[k]->GetUnit() != NULL ? mSearches[k]->GetUnit()->mUnitID : 0, mSearches[k]->GetGoal().GetX(),
                    mSearches[k]->GetGoal().GetY(), mSearches[k]->GetTurns());
            fprintf(file, OOS " Revs completed: %d. Tile Cap is: %d Pathfinder Type is: %d\n", machine->GetSteps(),
                    machine->FUN_004a4380(), machine->GetID());
        } else {
            fprintf(file, OOS " !!! UNKNOWN PATHFINDER! Can't Dynamic cast it!\n");
        }
    }
    fprintf(file, OOS " Graphs In progress: %d\n", (U32)mGraphSearches.size());
    for (k = 0; k < mGraphSearches.size(); k++) {
        GraphMachine *machine = dynamic_cast<GraphMachine *>(mGraphSearches[k]);
        if (machine != NULL) {
            fprintf(file, OOS "\n");
            fprintf(file, OOS " AutoPaths Queue[%d]: \n", k);
            fprintf(file, OOS " AutoPath for Unit: %d to (%d,%d) has been queued %d time.\n",
                    mSearches[k]->GetUnit() != NULL ? mSearches[k]->GetUnit()->mUnitID : 0, mSearches[k]->GetGoal().GetX(),
                    mSearches[k]->GetGoal().GetY(), mSearches[k]->GetTurns());
            fprintf(file, OOS " Revs completed: %d. Tile Cap is: %d\n", machine->EEAIAStarGraphMachineBase::GetSteps(),
                    machine->FUN_004a445c());
        } else {
            fprintf(file, OOS " !!! UNKNOWN GraphFinder! Can't Dynamic cast it!\n");
        }
    }
}

GraphMachine *EEPathManager::FUN_004a1351(U32 id)
{
    GraphMachine *machine = NULL;
    while (machine == NULL) {
        if (mFreeGraphMachines.size() == 0)
            break;
        if (mFreeGraphMachines.back()->GetCount() == DAT_00917bc8.FUN_004a66f7() + 1)
            machine = mFreeGraphMachines.back();
        else
            delete mFreeGraphMachines.back();
        mFreeGraphMachines.pop_back();
    }
    if (machine == NULL)
        machine = new GraphMachine(id, DAT_00917bc8.FUN_004a66f7() + 1);
    machine->mID = id;
    return machine;
}

TileMachine *EEPathManager::FUN_004a13ee(U32 id, EEMap *map)
{
    TileMachine *machine = NULL;
    if (mFreeMachines.size() > 0) {
        machine = mFreeMachines.back();
        mFreeMachines.pop_back();
        if (map != machine->GetGoal().mMap) {
            delete machine;
            machine = new TileMachine(kSearchLand, map);
        }
    } else {
        machine = new TileMachine(kSearchLand, map);
    }
    if (IS_FOR_SHIPS(id)) {
        EEAIPathGoalModifierSea *modifier = new EEAIPathGoalModifierSea(&machine->GetGoal());
        machine->GetGoal().FUN_0041d662(modifier);
        modifier->Dereference();
    }
    machine->mID = id;
    return machine;
}

EEPathManagerNode *EEPathManager::FUN_004a14b8()
{
    EEPathManagerNode *node = mNodes.New();
    node->FUN_004a665c();
    return node;
}

bool EEPathManager::FUN_004a14ce(EEComplexUnit *unit)
{
    bool result = false;
    if (mGraphSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mGraphSearches.begin(); i != mGraphSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                result = true;
                break;
            }
        }
    }
    return result;
}

bool EEPathManager::FUN_004a151c(EEComplexUnit *unit)
{
    bool result = true;
    if (mSearches.size() != 0 && unit != NULL) {
        for (std::deque<EEPathManagerNode *>::iterator i = mSearches.begin(); i != mSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                result = false;
                break;
            }
        }
    }
    return result;
}

bool EEPathManager::FUN_004a156e(EEComplexUnit *unit, U2DPoint<S32> &to)
{
    bool result = true;
    to.SetXY(0, 0);
    if (mSearches.size() != 0 && unit != NULL) {
        for (std::deque<EEPathManagerNode *>::iterator i = mSearches.begin(); i != mSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                EEPathManagerNode *node = *i;
                result = false;
                to = node->mGoal;
                break;
            }
        }
    }
    return result;
}

EEAutoPathRequest *EEPathManager::FUN_004a15e7(U32 player, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                               const Passable_0061e60c &passable, U32 id, S32 limit,
                                               EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn)
{
    EEAutoPathRequest *request = new EEAutoPathRequest(mNextRequest, player, from, to, passable);
    bool isRunning = false;
    mNextRequest++;
    FUN_004a1681(NULL, from, to, isRunning, player, request, id, limit, modifier, isInOneTurn);
    return request;
}

bool EEPathManager::FUN_004a164f(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to, U32 player,
                                 U32 id, S32 limit, EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn)
{
    bool isRunning = false;
    FUN_004a1681(unit, from, to, isRunning, player, NULL, id, limit, modifier, isInOneTurn);
    return isRunning;
}

bool EEPathManager::FUN_004a1681(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                 bool &isRunning, U32 player, EEAutoPathRequest *request, U32 id, S32 limit,
                                 EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn)
{
    EEPathManagerNode *node = NULL;
    GraphMachine *machine = FUN_004a1351(id);
    U2DPoint<S32> start = from;
    U2DPoint<S32> end = to;
    U2DPoint<S32> startTile = from;
    U2DPoint<S32> endTile = to;

    EEAIAStarPathGraphGoal &goal = machine->GetGoal();
    isRunning = false;
    if (unit != NULL)
        FUN_004a3492(unit);
    machine->FUN_004a441d();
    goal.FUN_0041e6b0();
    if (!isInOneTurn)
        goal.mStepsPerTurn = 15;
    if (modifier != NULL)
        goal.FUN_0041e6e8(modifier);

    FUN_004a668a(EEWorld::DAT_00918300.GetMap(), start);
    startTile = start;
    EEAIPathSubSector *startSubSector = DAT_00917bc8.GetSubSectorAt(start);
    start = startSubSector->mSector->mPlace;
    FUN_004a668a(EEWorld::DAT_00918300.GetMap(), end);
    endTile = end;
    EEAIPathSubSector *endSubSector = DAT_00917bc8.GetSubSectorAt(end);
    end = endSubSector->mSector->mPlace;

    goal.FUN_0041e704(unit);
    if (request != NULL)
        goal.SetPassable(request->mPassable);
    machine->FUN_004a4499(start, startSubSector->mID);
    machine->FUN_004a4470(end, endSubSector->mID);
    machine->mTarget = end;
    machine->mTargetID = endSubSector->mID;
    goal.mUnknown38 = end;
    goal.mStartSubSector = startSubSector;
    goal.mGoalSubSector = endSubSector;
    goal.mPlayer = player;
    if (limit <= 0)
        FUN_004a0ce8(machine, startTile, endTile);
    else
        machine->FUN_004a4463(limit);
    machine->FUN_004a505e();
    isRunning = machine->GetIsRunning();
    if (machine->GetIsRunning()) {
        node = FUN_004a14b8();
        node->FUN_004a09ce(request);
        node->FUN_004a09b4(unit);
        node->mGraphMachine = machine;
        node->SetGoal(endTile);
        node->mTurns = 1;
        mGraphSearches.push_back(node);
    } else {
        FUN_004a26e3(unit, request, machine);
        FUN_004a33bb(machine);
    }
    SPEND(6, mSearches.size());
    return false;
}

bool EEPathManager::FUN_004a189c(EEComplexUnit *unit, EEMap *map, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                 const U2DRectangle<S32> &bounds, std::vector<U2DPoint<S32> > &way, U32 id, S32 limit,
                                 EEAIBoundedPathGoalModifierBase *modifier, std::vector<U2DPoint<S32> > *tiles)
{
    U2DPoint<S32> theStart = from;
    U2DPoint<S32> start = theStart;
    U2DRectangle<S32> area = bounds;
    U2DPoint<S32> end = to;
    S32 steps = limit;

    way.clear();
    FUN_004a668a(map, start);
    FUN_004a668a(map, end);
    FUN_004a0ebc(map);
    EEAIAStarPathfindingGoalBase *goal = &mBoundedMachine->GetGoal();
    if (modifier != NULL) {
        mBoundedMachine->GetGoal().FUN_0041d662(modifier);
    } else if (IS_FOR_SHIPS(id)) {
        EEAIBPGModifierSea *sea = new EEAIBPGModifierSea(&mBoundedMachine->GetGoal());
        goal->FUN_0041d662(sea);
        sea->Dereference();
    }
    goal->FUN_0041d67e(unit);
    mBoundedMachine->FUN_004a43d5(start);
    mBoundedMachine->FUN_004a43a5(end);
    mBoundedMachine->mTarget = end;
    if (limit <= 0) {
        if (unit != NULL)
            FUN_004a0e2f(mBoundedMachine, unit, start, end);
        else
            mBoundedMachine->FUN_004a4387(kMostBoundedSteps);
        steps = mBoundedMachine->FUN_004a4380();
        if (steps > kMostBoundedSteps) {
            steps = kMostBoundedSteps;
            mBoundedMachine->FUN_004a4387(steps);
        }
    } else {
        if (limit > kMostBoundedSteps)
            steps = kMostBoundedSteps;
        mBoundedMachine->FUN_004a4387(steps);
    }
    if (area.GetWidth() == 0 || area.GetHeight() == 0) {
        area.SetTop(from.GetY() - steps - 1 > 0 ? from.GetY() - steps - 1 : 0);
        area.SetLeft(from.GetX() - steps - 1 > 0 ? from.GetX() - steps - 1 : 0);
        S32 last = map->GetSize() - 1;
        area.SetRight(from.GetX() + steps + 1 < last ? from.GetX() + steps + 1 : (map->mSize - 1));
        area.SetBottom(from.GetY() + steps + 1 < last ? from.GetY() + steps + 1 : last);
    }
    mBoundedMachine->GetGoal().mBounds = area;
    mBoundedMachine->mBounds = area;
    mBoundedMachine->FUN_004a4fe1();
    if (tiles == NULL)
        mBoundedMachine->FUN_004a4348(way);
    else
        mBoundedMachine->FUN_004a4335(way, *tiles);
    bool isThere = to.GetX() == mBoundedMachine->mTarget.GetX() && to.GetY() == mBoundedMachine->mTarget.GetY();
    mBoundedMachine->FUN_004a431b();
    return isThere;
}

#ifdef PORT
// Whether one can go straight from the middle of a tile to that of another, over nothing that costs more than open ground
static bool IsLineFree(EEAIAStarPathfindingGoal &goal, S32 x, S32 y, S32 toX, S32 toY)
{
    S32 width = UMAbs(toX - x);
    S32 height = UMAbs(toY - y);
    S32 stepX = toX > x ? 1 : -1;
    S32 stepY = toY > y ? 1 : -1;
    S32 side = width - height;              // on which side of the next corner the line goes by
    while (x != toX || y != toY) {
        S32 nextX = x;
        S32 nextY = y;
        S32 was = side;
        if (was >= 0) {
            nextX += stepX;
            side -= 2 * height;
        }
        if (was <= 0) {
            nextY += stepY;
            side += 2 * width;
        }
        if (was == 0 && (!goal.FUN_0041d4a0(nextX, y, false) || !goal.FUN_0041d4a0(x, nextY, false)))
            return false;
        if (!goal.FUN_0041d4a0(nextX, nextY, false) || goal.FUN_004a64b5(x, y, nextX, nextY) != (was == 0 ? 14u : 10u))
            return false;
        x = nextX;
        y = nextY;
    }
    return true;
}

// A way that goes from tile to tile knows eight directions. Where one can go straight, its places are moved onto the line;
// they stay about a tile apart, as their number is how the scripts and the graph's ways tell what is left
void EEPathManager::Straighten(EEAIAStarPathfindingGoal &goal, std::vector<GE3DPoint> &way)
{
    std::vector<GE3DPoint> straight;
    S32 at = (S32)way.size() - 1;
    if (at < 2)
        return;
    straight.push_back(way[at]);
    while (at > 0) {
        S32 x = UMFloor(way[at].GetX());
        S32 y = UMFloor(way[at].GetY());
        S32 next = at - 1;
        while (next > 0 && at - next < kLongestLine
               && IsLineFree(goal, x, y, UMFloor(way[next - 1].GetX()), UMFloor(way[next - 1].GetY())))
            next--;
        S32 width = UMFloor(way[next].GetX()) - x;
        S32 height = UMFloor(way[next].GetY()) - y;
        S32 count = UMAbs(width) > UMAbs(height) ? UMAbs(width) : UMAbs(height);
        for (S32 i = 1; i < count; i++)
            straight.push_back(GE3DPoint(way[at].GetX() + (float)(width * i) / (float)count,
                                         way[at].GetY() + (float)(height * i) / (float)count, 0.0f));
        straight.push_back(way[next]);
        at = next;
    }
    way.assign(straight.rbegin(), straight.rend());
}

bool EEPathManager::FindWayAtOnce(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                  std::vector<GE3DPoint> &way)
{
    way.clear();
    if (!IsFixed(kFixWaysAreFoundAtOnce) || mStepsLeft <= 0 || from.GetX() == -10000 || from.GetY() == -10000)
        return false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U2DPoint<S32> start = from;
    U2DPoint<S32> end = to;
    FUN_004a668a(map, start);
    FUN_004a668a(map, end);

    TileMachine *machine = FUN_004a13ee(SEARCH_OF(unit), map);
    EEAIAStarPathfindingGoal &goal = machine->GetGoal();
    machine->FUN_00421527();
    machine->FUN_004a43b7(-1);
    FUN_004a0e2f(machine, unit, start, end);
    S32 most = mStepsLeft < kStepsOfAWay ? mStepsLeft : kStepsOfAWay;
    if (machine->FUN_004a4380() > most)
        machine->FUN_004a4387(most);
    machine->FUN_004a43d5(start);
    machine->FUN_004a4394(end.GetX(), end.GetY());
    machine->mTarget = end;
    goal.mUnknown54 = end;
    goal.FUN_0041d67e(unit);
    machine->mNoCorners = true;
    machine->FUN_004a4fe1();
    mStepsLeft -= machine->GetSteps();
    bool isThere = !goal.mIsPartial;
    if (isThere) {
        machine->FUN_004a4357(way);
        if (IsFixed(kFixWaysAreStraight))
            Straighten(goal, way);
    }
    machine->FUN_004a431b();
    FUN_004a3414(machine);
    return isThere && !way.empty();
}

void EEPathManager::TakeWay(EEComplexUnit *unit, const U2DPoint<S32> &to, std::vector<GE3DPoint> &way)
{
    unit->SetUnknown2d4(unit->mUnknown2d4 + 1);
    if ((!unit->GetPlayer()->Slot74() || unit->GetPlayer()->GetPlayerNumber() == 0) && !unit->mUnknown341 && unit->mUnknown1cc == NULL)
        FUN_004a0b53(unit, to);
    FUN_004a35aa(unit, true);
    unit->FUN_005e9770();
    unit->SetUnknown33e(true);
    unit->mUnknown194.clear();
    unit->FUN_005ee4e6(way, true);
    unit->FUN_005ee3d2();
    if (unit->mCurrentGoal != NULL)
        unit->mCurrentGoal->FUN_00611065(unit);
}
#endif

void EEPathManager::FUN_004a1aff(EEComplexUnit *unit, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                 bool isInOneTurn, S32 limit, bool withGraph, EEAIGraphPathGoalModifierBase *modifier)
{
    U2DPoint<S32> next;
    U2DPoint<S32> end = to;
    U2DPoint<S32> start = from;
    bool isRunning = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    bool isAlone = true;                            // the graph gave no places on the way

    if (from.GetX() == -10000 || from.GetY() == -10000)
        return;
    FUN_004a668a(map, start);
    FUN_004a668a(map, end);
    if (withGraph) {
        isRunning = FUN_004a164f(unit, from, end, unit->GetPlayer()->GetPlayerNumber(), kSearchLand, -1, modifier, isInOneTurn);
        if (!isRunning) {
            EEUGLocation *location = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
            if (location != NULL && location->mIsAutoWaypoint)
                end.SetXY((S32)location->mLocation.GetX(), (S32)location->mLocation.GetY());
        }
        isAlone = unit->mWaypoints.size() == 0;
    }
    if (unit != NULL && !isAlone)
        return;

#ifdef PORT
    std::vector<GE3DPoint> whole;
    if (!isInOneTurn && limit <= 0 && !(isRunning && withGraph) && FindWayAtOnce(unit, start, end, whole)) {
        TakeWay(unit, to, whole);
        return;
    }
#endif
    U32 id = SEARCH_OF(unit);
    unit->SetUnknown2d4(unit->mUnknown2d4 + 1);
    if ((!unit->GetPlayer()->Slot74() || unit->GetPlayer()->GetPlayerNumber() == 0) && !unit->mUnknown341 && unit->mUnknown1cc == NULL)
        FUN_004a0b53(unit, to);
    FUN_004a35aa(unit, false);
    if (!isInOneTurn) {
        next = end;
        bool isEnough = FUN_004a24e1(unit, map, id, start, next);
        start = next;
        if (isEnough)
            return;
    }
    if (isRunning && withGraph)
        return;

    EEPathManagerNode *node = FUN_004a14b8();
    TileMachine *machine = FUN_004a13ee(id, map);
    EEAIAStarPathfindingGoalBase *goal = &machine->GetGoal();
    machine->FUN_00421527();
    machine->FUN_004a43b7(isInOneTurn ? -1 : 15);
    if (limit <= 0)
        FUN_004a0e2f(machine, unit, start, end);
    else
        machine->FUN_004a4387(limit);
    node->FUN_004a09b4(unit);
    node->mMachine = machine;
    node->SetGoal(end);
    machine->FUN_004a43d5(start);
    machine->FUN_004a4394(end.GetX(), end.GetY());
    machine->mTarget = end;
    goal->mUnknown54 = end;
    goal->FUN_0041d67e(unit);
    machine->mNoCorners = true;
    machine->FUN_004a4fe1();
    if (machine->GetIsRunning()) {
        node->mTurns = 1;
        mSearches.push_back(node);
    } else {
        FUN_004a327e(node);
        machine->FUN_004a431b();
        FUN_004a3414(machine);
        FUN_004a3476(node);
    }
}

EEPathManagerNode *EEPathManager::FUN_004a1db8(EEComplexUnit *unit)
{
    EEPathManagerNode *result = NULL;
    if (mSearches.size() != 0 && unit != NULL) {
        for (std::deque<EEPathManagerNode *>::iterator i = mSearches.begin(); i != mSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                result = *i;
                break;
            }
        }
    }
    return result;
}

bool EEPathManager::FUN_004a1e11(EEComplexUnit *unit, EEMap *map, U32 id, const U2DPoint<S32> &from,
                                 const U2DPoint<S32> &to, std::vector<GE3DPoint> &way, S32 distance, S32, bool &unknown)
{
    std::vector<GE3DPoint> found;
    U2DRectangle<S32> bounds;
    U2DPoint<S32> start = from;
    U2DPoint<S32> end = to;

    unknown = false;
    FUN_004a668a(map, start);
    FUN_004a668a(map, end);
    FUN_004a0ebc(map);
    FUN_004a0ebc(map);
    bounds.SetTop(from.GetY() - distance > 0 ? from.GetY() - distance : 0);
    bounds.SetLeft(from.GetX() - distance > 0 ? from.GetX() - distance : 0);
    bounds.SetRight(from.GetX() + distance < map->GetSize() - 1 ? from.GetX() + distance : map->GetSize() - 1);
    bounds.SetBottom(from.GetY() + distance < map->GetSize() - 1 ? from.GetY() + distance : map->GetSize() - 1);
    mBoundedMachine->GetGoal().mBounds = bounds;
    mBoundedMachine->mBounds = bounds;
    if (IS_FOR_SHIPS(id)) {
        EEAIBPGModifierSea *sea = new EEAIBPGModifierSea(&mBoundedMachine->GetGoal());
        mBoundedMachine->GetGoal().FUN_0041d662(sea);
        sea->Dereference();
    }
    EEAIAStarBoundedPathGoal &goal = mBoundedMachine->GetGoal();
    mBoundedMachine->FUN_00421527();
    goal.mLimit = distance;
    mBoundedMachine->FUN_004a43d5(start);
    mBoundedMachine->FUN_004a43a5(end);
    goal.mUnknown54 = end;
    goal.mStepsPerTurn = -1;
    goal.FUN_0041d67e(unit);
    mBoundedMachine->GetGoal().mUnknown72 = true;
    mBoundedMachine->FUN_004a4fe1();
    mBoundedMachine->FUN_004a4357(found);
    bool isThere;
    if (mBoundedMachine->mTarget.GetX() == end.GetX() && mBoundedMachine->mTarget.GetY() == end.GetY()) {
        isThere = true;
        for (S32 i = found.size() - 1; i >= 0; i--)
            way.push_back(found[i]);
    } else {
        isThere = false;
    }
    goal.FUN_0041d5dd();
    mBoundedMachine->FUN_004a431b();
    return isThere;
}

void EEPathManager::FUN_004a2034(std::vector<GE3DPoint> &way, const std::deque<EEWaypoint> &waypoints, EEComplexUnit *unit)
{
    std::vector<GE3DPoint> rest;
    bool isFound = false;

    SPEND(2, way.size());
    rest.reserve(way.size() > waypoints.size() ? way.size() : waypoints.size());
    for (S32 i = waypoints.size() - 1; i >= 0 && !isFound; i--) {
        S32 y = UMFloor(waypoints[i].mLocation.GetY());
        S32 x = UMFloor(waypoints[i].mLocation.GetX());
        for (S32 j = way.size() - 1; j >= 0; j--) {
            if (UMFloor(way[j].GetX()) == x && UMFloor(way[j].GetY()) == y) {
                isFound = true;
                break;
            }
        }
        if (!isFound)
            rest.push_back(waypoints[i].mLocation);
    }
    if (!isFound)
        return;
    {
        for (S32 k = rest.size() - 1; k >= 0; k--)
            way.push_back(rest[k]);
    }
}

// The second comparison is inside of the floor: a place in the middle of a tile is never
// found, so nothing is dropped, and the unit goes back to where it was when the
// search began (docs/BUGS.md)
bool EEPathManager::FUN_004a2214(EEComplexUnit *unit, std::vector<GE3DPoint> &way)
{
    S32 least = unit->mWaypoints.size() < way.size() ? unit->mWaypoints.size() : way.size();
    S32 x = UMFloor(unit->GetX());
    S32 y = UMFloor(unit->GetY());
    bool result = false;
    for (S32 i = way.size() - 1; i > least; i--) {
#ifdef PORT
        if (UMFloor(way[i].GetX()) == x
            && (IsFixed(kFixNewWaysBeginWhereTheUnitIs) ? UMFloor(way[i].GetY()) == y : UMFloor(way[i].GetY() == y) != 0)) {
#else
        if (UMFloor(way[i].GetX()) == x && UMFloor(way[i].GetY() == y)) {
#endif
            result = true;
            way.erase(way.begin() + i, way.end());
            unit->FUN_005e9770();
            break;
        }
    }
    return result;
}

void EEPathManager::FUN_004a239f(EEComplexUnit *unit, std::vector<GE3DPoint> &way)
{
    if (unit == NULL || FUN_004a2214(unit, way))
        return;
    std::deque<EEWaypoint> &waypoints = unit->mWaypoints;
    if (way.size() != 0 && waypoints.size() != 0) {
        if (UMFloor(way.back().GetX()) != UMFloor(waypoints.back().mLocation.GetX())
            || UMFloor(way.back().GetY()) != UMFloor(waypoints.back().mLocation.GetY()))
            way.push_back(waypoints.back().mLocation);
    }
    for (S32 i = waypoints.size() - 2; i >= 0; i--)
        way.push_back(waypoints[i].mLocation);
    if (way.size() != 0)
        unit->FUN_005e9770();
}

bool EEPathManager::FUN_004a24e1(EEComplexUnit *unit, EEMap *map, U32 id, const U2DPoint<S32> &from, U2DPoint<S32> &to)
{
    EEPathManagerNode *node = FUN_004a14b8();
    FUN_004a0ebc(map);
    EEAIAStarPathfindingGoalBase *goal = &mBoundedMachine->GetGoal();
    if (IS_FOR_SHIPS(id)) {
        EEAIBPGModifierSea *sea = new EEAIBPGModifierSea(&mBoundedMachine->GetGoal());
        goal->FUN_0041d662(sea);
        sea->Dereference();
    }
    goal->FUN_0041d67e(unit);
    node->FUN_004a09b4(unit);
    node->mMachine = mBoundedMachine;
    node->SetGoal(to);
    mBoundedMachine->FUN_004a43d5(from);
    mBoundedMachine->FUN_004a43a5(to);
    mBoundedMachine->mTarget = to;

    U32 distance = UMAbs(from.GetX() - to.GetX()) + UMAbs(from.GetY() - to.GetY());
    if (distance > 20)
        distance = distance / 20;
    S32 steps = (S32)mSearches.size() > 10 ? 11 : mSearches.size() + 4;
    steps += distance;
    mBoundedMachine->FUN_004a4387(steps);
    U2DRectangle<S32> bounds;
    bounds.SetTop(from.GetY() - steps - 1 > 0 ? from.GetY() - steps - 1 : 0);
    bounds.SetLeft(from.GetX() - steps - 1 > 0 ? from.GetX() - steps - 1 : 0);
    S32 last = map->GetSize() - 1;
    bounds.SetRight(from.GetX() + steps + 1 < last ? from.GetX() + steps + 1 : last);
    bounds.SetBottom(from.GetY() + steps + 1 < last ? from.GetY() + steps + 1 : last);
    mBoundedMachine->GetGoal().mBounds = bounds;
    mBoundedMachine->mBounds = bounds;
    mBoundedMachine->FUN_004a4fe1();
    FUN_004a327e(node);
    bool isEnough = mBoundedMachine->GetGoal().mUnknown2d;
    to = mBoundedMachine->mTarget;
    unit->SetUnknown33e(true);
    unit->mUnknown194.clear();
    mBoundedMachine->FUN_004a431b();
    FUN_004a3476(node);
    return isEnough;
}

bool EEPathManager::FUN_004a26e3(EEComplexUnit *unit, EEAutoPathRequest *request, GraphMachine *machine)
{
    std::vector<S32> way;
    U2DPoint<S32> place;
    U2DPoint<S32> first;
    S32 distance = 0;
    bool isBehind = false;
    bool isNew = false;

    machine->FUN_004a4446(way);
    if (unit != NULL) {
        EEUGLocation *location = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
        std::deque<EEUnitGoal *> &goals = unit->GetGoalQueue(0).mGoals;
        if (unit->mCurrentGoal != NULL)
            unit->mCurrentGoal->mUnknown1d = true;
        bool isForced = location == NULL || location->mIsForcedMove;
        EEUGAttackUnit *attack;
        if (location == NULL && (attack = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal())) != NULL && !attack->mUnknown1c) {
            isBehind = true;
            if (goals.size() <= 1)
                goto done;
        } else if (goals.size() == 0
                   || (goals.back()->mKind == 1 && ((EEUGLocation *)goals.back())->mIsAutoWaypoint)) {
            goto done;
        }
        if (way.size() > 1 && unit->mTile != NULL) {
            for (S32 i = 0; i < (S32)way.size() - 2; i++) {
                place = DAT_00917bc8.GetSubSectors()[(U16)way[i]]->mCenter;
                EEUGLocation *goal = new EEUGLocation(place.GetX() + 0.5f, place.GetY() + 0.5f, 0.0f,
                                                      unit->mCurrentGoal != NULL && unit->mCurrentGoal->mUnknown1c,
                                                      isForced, false, 0.0f, true, 0);
                if (!isBehind) {
                    unit->FUN_005f05bd(goal, true, 0);
                    isNew = true;
                } else {
                    unit->GetGoalQueue(0).FUN_005f5b65(1, goal);
                    unit->FUN_005efc7c();
                    unit->FUN_005efc8e();
                }
            }
            unit->FUN_005efc7c();
            unit->FUN_005efc8e();
            if (isNew)
                unit->EnterState(8000);
        }
    } else if (request != NULL) {
        request->mWay.clear();
        if (way.size() != 0) {
            first = DAT_00917bc8.FUN_004a66e7(way.back())->mCenter;
            request->mWay.push_back(first);
            if (machine->GetGoal().mStartSubSector != NULL)
                distance = UMAbs(machine->GetGoal().mStartSubSector->mCenter.GetX() - first.GetX())
                    + UMAbs(machine->GetGoal().mStartSubSector->mCenter.GetY() - first.GetY());
        }
        for (S32 i = way.size() - 2; i >= 0; i--) {
            place = DAT_00917bc8.FUN_004a66e7(way[i])->mCenter;
            request->mWay.push_back(place);
            distance += UMAbs(place.GetX() - first.GetX()) + UMAbs(place.GetY() - first.GetY());
#ifdef PORT
            first = place;
#endif
        }
        request->mUnknown48 = distance;
        request->mIsDone = true;
    }

done:
    return machine->GetGoal().mGoalSubSector->mID == machine->mTargetID;
}

bool EEPathManager::FUN_004a2a4c(EEPathManagerNode *node)
{
    EEComplexUnit *unit = node->mUnit;
    U2DPoint<S32> from;
    U2DPoint<S32> to;
    bool result = FUN_004a26e3(unit, node->GetRequest(), (GraphMachine *)node->GetGraphMachine());
    if (unit != NULL) {
        const S32 &tileX = node->mUnit->GetTileX();
        U32 tileY = node->mUnit->GetTileY();
        from.SetX(tileX);
        U32 theTileY = tileY;
        from.SetY(theTileY);
        EEUGLocation *location = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
        if (location != NULL && location->mIsAutoWaypoint && unit->mTile != NULL) {
            to.SetXY(UMFloor(location->mLocation.GetX()), UMFloor(location->mLocation.GetY()));
            unit->FUN_005e9770();
            FUN_004a1aff(unit, from, to, false, -1, false, NULL);
        }
    }
    return result;
}

void EEPathManager::FUN_004a2b29(EEPathManagerNode *node)
{
    std::vector<GE3DPoint> way;
    std::vector<GE3DPoint> joined;
    std::vector<GE3DPoint> shortcut;
    EEAIAStarMachineBase *machine = node->mMachine;
    EEComplexUnit *unit = node->mUnit;
    U2DRectangle<S32> bounds;
    U2DPoint<S32> from;
    U2DPoint<S32> to;

    machine->FUN_004a4357(way);
#ifdef PORT
    if (IsFixed(kFixWaysAreStraight) && machine->mID != kSearchBounded)
        Straighten(((TileMachine *)machine)->GetGoal(), way);
#endif
    unit->SetUnknown33e(true);
    unit->mUnknown194.clear();
    if (way.size() > unit->mWaypoints.size() && (S32)unit->mWaypoints.size() != 0
        && (S32)(way.size() - unit->mWaypoints.size()) >= 0) {
        from = unit->GetTilePoint();
        to.SetXY(UMFloor(way[way.size() - unit->mWaypoints.size()].GetX()),
                 UMFloor(way[way.size() - unit->mWaypoints.size()].GetY()));
        if (from.DistanceToSquared(to) <= 2)
            FUN_004a2214(unit, way);
    }
    if ((S32)unit->mWaypoints.size() >= 1
        && (way.size() > 4
            || (way.size() != 0
                && (UMAbs(UMFloor(unit->mWaypoints.front().mLocation.GetX()) - unit->mTileX) > 1
                    || UMAbs(UMFloor(unit->mWaypoints.front().mLocation.GetY()) - unit->mTileY) > 1)))) {
        FUN_004a0ebc(EEWorld::DAT_00918300.GetMap());
        U32 count = way.size() < 10 ? way.size() : 10;
        to.SetXY(UMFloor(way[way.size() - count].GetX()), UMFloor(way[way.size() - count].GetY()));
        from.SetXY(unit->mTileX, unit->mTileY);
        bounds.SetTop(from.GetY() - 26 > 0 ? from.GetY() - 26 : 0);
        bounds.SetLeft(from.GetX() - 26 > 0 ? from.GetX() - 26 : 0);
        bounds.SetBottom(from.GetY() + 26 < EEWorld::DAT_00918300.GetMap()->GetSize() - 1
                             ? from.GetY() + 26 : EEWorld::DAT_00918300.GetMap()->GetSize() - 1);
        bounds.SetRight(from.GetX() + 26 < EEWorld::DAT_00918300.GetMap()->GetSize() - 1
                            ? from.GetX() + 26 : EEWorld::DAT_00918300.GetMap()->GetSize() - 1);
        mBoundedMachine->mBounds = bounds;
        mBoundedMachine->GetGoal().mBounds = bounds;
        mBoundedMachine->GetGoal().mLimit = 50;
        if (IS_FOR_SHIPS(machine->mID)) {
            EEAIBPGModifierSea *sea = new EEAIBPGModifierSea(&mBoundedMachine->GetGoal());
            mBoundedMachine->GetGoal().FUN_0041d662(sea);
            sea->Dereference();
        }
        bool isJoined = false;
        if (FUN_004a3757(mBoundedMachine, unit, from, to, 50)) {
            mBoundedMachine->GetGoal().FUN_0041ce5f(shortcut);
            isJoined = FUN_004a37a7(way, shortcut, joined, count);
        }
        if (isJoined) {
            unit->FUN_005e9770();
            unit->FUN_005ee4e6(joined, true);
        } else if (way.size() != 0) {
            mBoundedMachine->GetGoal().FUN_0041ce5f(shortcut);
            S32 found = -1;
            if (shortcut.size() != 0) {
                S32 y = UMFloor(shortcut[0].GetY());
                S32 x = UMFloor(shortcut[0].GetX());
                for (S32 i = (way.size() > 10 ? 10 : way.size()) - 1; i >= 0; i--) {
                    if (UMFloor(way[i].GetX()) == x && UMFloor(way[i].GetY()) == y) {
                        found = way.size() - i;
                        break;
                    }
                }
            }
            if (found != -1) {
                if (FUN_004a37a7(way, shortcut, joined, found)) {
                    unit->FUN_005e9770();
                    unit->FUN_005ee4e6(joined, true);
                }
            } else {
                FUN_004a239f(unit, way);
                unit->FUN_005ee4e6(way, true);
            }
        }
        mBoundedMachine->FUN_004a431b();
    } else {
        FUN_004a239f(unit, way);
        unit->FUN_005ee4e6(way, true);
    }
    unit->FUN_005ee3d2();
    if (unit->mCurrentGoal != NULL)
        unit->mCurrentGoal->FUN_00611065(unit);
}

void EEPathManager::FUN_004a3136(RTSMap *map)
{
    for (S32 i = mUnknownac.size() - 1; i >= 0; i--) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(mUnknownac[i].first));
        if (unit != NULL) {
            S32 x = mUnknownac[i].second.GetX();
            S32 y = mUnknownac[i].second.GetY();
            unit->FUN_005e9770();
            EEUGLocation *location = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
            bool withGraph = unit->mCurrentGoal != NULL && (location == NULL || !location->mIsAutoWaypoint);
            U2DPoint<S32> from;
            from.SetX(unit->mTileX);
            from.SetY(unit->mTileY);
            FUN_004a1aff(unit, from, mUnknownac[i].second, false, -1, withGraph, NULL);
        }
    }
    mUnknownac.clear();
}

void EEPathManager::FUN_004a327e(EEPathManagerNode *node)
{
    bool isFirst;
    bool isDone;
    if (node->mMachine->mID == kSearchBounded) {
        isFirst = ((BoundedMachine *)node->mMachine)->GetGoal().mUnknown2a;
        isDone = ((BoundedMachine *)node->mMachine)->GetGoal().mUnknown2d;
    } else {
        isFirst = ((TileMachine *)node->mMachine)->GetGoal().mUnknown2a;
        isDone = ((TileMachine *)node->mMachine)->GetGoal().mUnknown2d;
    }
    if (isFirst && !isDone)
        FUN_004a32c0(node);
    else
        FUN_004a2b29(node);
}

void EEPathManager::FUN_004a32c0(EEPathManagerNode *node)
{
    std::vector<GE3DPoint> way;
    EEComplexUnit *unit = node->mUnit;
    node->mMachine->FUN_004a4357(way);
    unit->FUN_005ee4e6(way, false);
    unit->SetUnknown33e(true);
    unit->mUnknown194.clear();
    unit->FUN_005ee3d2();
}

void EEPathManager::FUN_004a332b()
{
#ifdef PORT
    mStepsLeft = kStepsAtOnce;
#endif
    if (mBoundedMachine != NULL)
        mBoundedMachine->FUN_004a431b();
    delete mBoundedMachine;
    mBoundedMachine = NULL;
    FUN_004a0c11();
    FUN_004a0b92();
    FUN_004a0c9c();
    mDestinations.clear();
    mNodes.DumpStats(false);
    mNodes.Clear();
    mNodes.SetSize(50, 50, 2);
    mNextCount = 0;
    mNextCheck = 0;
    mUnknowncc = 0;
    mNextRequest = 0;
    mIsChangePending = false;
    mChangeTime = 0;
}

void EEPathManager::FUN_004a33bb(GraphMachine *machine)
{
    machine->FUN_004a441d();
    machine->mIsRunning = false;
    if (mFreeGraphMachines.size() < 25) {
        machine->GetGoal().FUN_00464072();
        machine->GetGoal().FUN_0041e704(NULL);
        mFreeGraphMachines.push_back(machine);
    } else {
        delete machine;
    }
}

void EEPathManager::FUN_004a3414(EEAIAStarMachineBase *freed)
{
    TileMachine *machine = (TileMachine *)freed;
    machine->FUN_004a431b();
    machine->mIsRunning = false;
    if (mFreeMachines.size() < 35) {
        machine->GetGoal().FUN_0041d5dd();
        machine->GetGoal().FUN_0041d67e(NULL);
        mFreeMachines.push_back(machine);
    } else {
        delete machine;
    }
}

void EEPathManager::FUN_004a3476(EEPathManagerNode *node)
{
    node->FUN_004a099f();
    mNodes.Delete(node);
}

void EEPathManager::FUN_004a3492(EEComplexUnit *unit)
{
    if (mGraphSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mGraphSearches.begin(); i != mGraphSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                FUN_004a33bb((GraphMachine *)(*i)->mGraphMachine);
                FUN_004a3476(*i);
                mGraphSearches.erase(i);
                return;
            }
        }
    }
}

void EEPathManager::FUN_004a351e(EEAutoPathRequest *request)
{
    if (mGraphSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mGraphSearches.begin(); i != mGraphSearches.end(); ++i) {
            if ((*i)->mRequest == request) {
                FUN_004a33bb((GraphMachine *)(*i)->mGraphMachine);
                FUN_004a3476(*i);
                mGraphSearches.erase(i);
                return;
            }
        }
    }
}

void EEPathManager::FUN_004a35aa(EEComplexUnit *unit, bool withGraph)
{
    if (withGraph)
        FUN_004a3492(unit);
    if (mSearches.size() != 0) {
        for (std::deque<EEPathManagerNode *>::iterator i = mSearches.begin(); i != mSearches.end(); ++i) {
            if ((*i)->mUnit == unit) {
                FUN_004a3414((*i)->mMachine);
                FUN_004a3476(*i);
                mSearches.erase(i);
                return;
            }
        }
    }
}

void EEPathManager::FUN_004a3641()
{
#ifdef PORT
    if (IsFixed(kFixWaysKnowNewBuildings)) {
        // what changed in this tick, as the next one asks for ways
        const S32 kMostSectors = 16;
        for (S32 i = 0; i < kMostSectors && mIsChangePending && mGraphSearches.size() == 0; i++)
            mIsChangePending = !DAT_00917bc8.FUN_004278c3();
        return;
    }
#endif
    if (mChangeTime <= gPhysicsThread->GetTime() && mGraphSearches.size() == 0) {
        if (!DAT_00917bc8.FUN_004278c3())
            mChangeTime = gPhysicsThread->GetTime() + 100;
        else
            mIsChangePending = false;
    }
}

void EEPathManager::FUN_004a368e()
{
    if (mBoundedMachine != NULL)
        mBoundedMachine->FUN_004a431b();
    delete mBoundedMachine;
    mBoundedMachine = NULL;
    FUN_004a0c11();
    FUN_004a0b92();
    FUN_004a0c9c();
    mDestinations.clear();
    mNodes.DumpStats(true);
    mNodes.Clear();
    EEAIAStarGraphStorage::FUN_0041a1bd();
    EEAIAStarStorage::FUN_0041f759();
}

void EEPathManager::FUN_004a36f3(bool isPending, bool isUrgent)
{
    if (mIsChangePending != isPending) {
        if (isPending == true) {
            if (isUrgent)
                mChangeTime = gPhysicsThread->GetTime() + 1;
            else
                mChangeTime = gPhysicsThread->GetTime() + URound(EEWorld::DAT_00918300.GetGameSpeed() * 10000.0f);
        }
        mIsChangePending = isPending;
    }
#ifdef PORT
    // what is urgent doesn't wait for a building's 10 s
    else if (IsFixed(kFixGatesAreOpenForPathsAtOnce) && isPending && isUrgent && mChangeTime > gPhysicsThread->GetTime() + 1)
        mChangeTime = gPhysicsThread->GetTime() + 1;
#endif
}

bool EEPathManager::FUN_004a3757(BoundedMachine *machine, EEComplexUnit *unit, const U2DPoint<S32> &from,
                                 const U2DPoint<S32> &to, S32 limit)
{
    machine->GetGoal().mLimit = limit;
    machine->GetGoal().FUN_0041d67e(unit);
    machine->GetGoal().mUnknown2a = true;
    machine->FUN_004a43d5(from);
    machine->FUN_004a43a5(to);
    machine->FUN_004a4fe1();
    return !machine->GetGoal().mIsPartial;
}

bool EEPathManager::FUN_004a37a7(const std::vector<GE3DPoint> &way, const std::vector<GE3DPoint> &other,
                                 std::vector<GE3DPoint> &result, S32 count)
{
    bool isJoined = false;
    if (&result != NULL && other.size() > 0) {
        S32 x = UMFloor(way[way.size() - count].GetX());
        S32 y = UMFloor(way[way.size() - count].GetY());
        S32 otherX = UMFloor(other.front().GetX());
        S32 otherY = UMFloor(other.front().GetY());
        if (x == otherX && y == otherY) {
            result.reserve(way.size() + other.size());
            U32 i;
            for (i = 0; i < way.size() - count; i++)
                result.push_back(way[i]);
            for (i = 0; i < other.size(); i++)
                result.push_back(other[i]);
            isJoined = true;
        }
    }
    return isJoined;
}

void EEPathManager::FUN_004a396b()
{
#ifdef PORT
    mStepsLeft = kStepsAtOnce;
#endif
    if (mGraphSearches.size() != 0)
        FUN_004a399b();
    if (mSearches.size() != 0)
        FUN_004a3f1a();
    if (mIsChangePending)
        FUN_004a3641();
}

void EEPathManager::FUN_004a399b()
{
    EEPathManagerNode *node = NULL;
    S32 steps = 0;
#ifdef PORT
    const S32 kStepsPerTick = IsFixed(kFixWaysAreFoundAtOnce) ? kStepsOfTheQueue : ::kStepsPerTick;
    const S32 kStepsPerTurn = IsFixed(kFixWaysAreFoundAtOnce) ? kStepsOfATurn : ::kStepsPerTick;
#else
    const S32 kStepsPerTurn = kStepsPerTick;
#endif
    while (mGraphSearches.size() != 0 && steps < kStepsPerTick) {
        node = mGraphSearches.front();
#ifdef PORT
        // with what it found the unit asks anew, which takes its search from the queue
        bool isTaken = IsFixed(kFixWaysAreFoundAtOnce);
        if (isTaken)
            mGraphSearches.pop_front();
#endif
        GraphMachine *machine = (GraphMachine *)node->mGraphMachine;
        machine->FUN_004a505e();
        bool isRunning = machine->GetIsRunning();
        node->mTurns++;
        if (!isRunning) {
            steps += machine->mStepsThisTurn;
            FUN_004a2a4c(node);
            FUN_004a33bb(machine);
            FUN_004a3476(node);
        } else {
            steps += machine->mStepsThisTurn;
            U32 stepsPerTurn = machine->FUN_004a4455();
            if (stepsPerTurn < (U32)kStepsPerTurn)
                machine->FUN_004a448c(stepsPerTurn + 1);
            mGraphSearches.push_back(node);
        }
#ifdef PORT
        if (!isTaken)
#endif
        mGraphSearches.pop_front();
    }
}

void EEPathManager::FUN_004a3a54()
{
    std::vector<std::pair<UnitDestination_004a41ab, U32> > counts;
    std::deque<UnitDestination_004a41ab>::iterator last;
    U32 since = gPhysicsThread->GetTime();
    if (since > 5500)
        since -= 5500;
    if (!EEWorld::DAT_00918300.mUnknownb98) {
        for (last = mDestinations.begin(); last != mDestinations.end(); ++last) {
            if ((*last).mTime <= since) {
                mDestinations.erase(last, mDestinations.end());
                break;
            }
            U32 unit = (*last).mUnit;
            S32 i;
            for (i = counts.size() - 1; i >= 0; i--) {
                if (counts[i].first.mUnit == unit && counts[i].first.mPlace.IsAt((*last).mPlace)) {
                    counts[i].second++;
                    break;
                }
            }
            if (i == -1)
                counts.push_back(std::make_pair(*last, 1));
        }
        for (S32 i = counts.size() - 1; i >= 0; i--) {
            if (counts[i].second > 1) {
                std::map<U32, DestinationCounts *> &unitCounts = mDestinationCounts;
                std::map<U32, DestinationCounts *>::iterator unit = unitCounts.find(counts[i].first.mUnit);
                if (unit != mDestinationCounts.end()) {
                    DestinationCounts::iterator place = (*unit).second->find(counts[i].first.mPlace);
                    if (place != (*unit).second->end())
                        (*place).second++;
                    else
                        (*unit).second->insert(std::make_pair(counts[i].first.mPlace, counts[i].second));
                } else {
                    DestinationCounts *places = new DestinationCounts;
                    places->insert(std::make_pair(counts[i].first.mPlace, counts[i].second));
                    unitCounts.insert(std::make_pair(counts[i].first.mUnit, places));
                }
            }
        }
    }
    mDestinations.clear();
}

void EEPathManager::FUN_004a3e19()
{
    std::vector<U32> units;
    std::map<U32, DestinationCounts *>::iterator i;
    DestinationCounts::iterator j;
    if (!EEWorld::DAT_00918300.mUnknownb98) {
    for (i = mDestinationCounts.begin(); i != mDestinationCounts.end(); ++i) {
        for (j = (*i).second->begin(); j != (*i).second->end(); ++j) {
            if ((*j).second >= 8) {
                units.push_back((*i).first);
                break;
            }
        }
    }
    FUN_004a0c9c();
    for (S32 k = units.size() - 1; k >= 0; k--) {
        EEComplexUnit *unit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit(units[k]));
        if (unit != NULL) {
            FUN_004a35aa(unit, true);
            unit->GetPlayer()->FUN_0043f4ed(unit);
        }
    }
    }
}

void EEPathManager::FUN_004a3f1a()
{
    EEPathManagerNode *node = NULL;
    U32 time = gPhysicsThread->GetTime();
    S32 steps = 0;
#ifdef PORT
    const S32 kStepsPerTick = IsFixed(kFixWaysAreFoundAtOnce) ? kStepsOfTheQueue : ::kStepsPerTick;
    const S32 kStepsPerTurn = IsFixed(kFixWaysAreFoundAtOnce) ? kStepsOfATurn : ::kStepsPerTick;
#else
    const S32 kStepsPerTurn = kStepsPerTick;
#endif
    while (mSearches.size() != 0 && steps < kStepsPerTick) {
        node = mSearches.front();
#ifdef PORT
        // with what it found the unit asks anew, which takes its search from the queue
        bool isTaken = IsFixed(kFixWaysAreFoundAtOnce);
        if (isTaken)
            mSearches.pop_front();
#endif
        TileMachine *machine = (TileMachine *)node->mMachine;
        machine->FUN_004a4fe1();
        bool isRunning = machine->GetIsRunning();
        node->mTurns++;
        if (!isRunning) {
            steps += machine->mStepsThisTurn;
            FUN_004a327e(node);
            FUN_004a3414(machine);
            FUN_004a3476(node);
        } else {
            steps += machine->mStepsThisTurn;
            U32 stepsPerTurn = machine->FUN_004a4379();
            if (stepsPerTurn < (U32)kStepsPerTurn)
                machine->FUN_004a43b7(stepsPerTurn + 1);
            mSearches.push_back(node);
        }
#ifdef PORT
        if (!isTaken)
#endif
        mSearches.pop_front();
    }
    if (mNextCount <= time) {
        if (mDestinations.size() > 0)
            FUN_004a3a54();
        mNextCount = time + 10000;
    }
    if (mNextCheck <= time) {
        if (mDestinationCounts.size() > 0)
            FUN_004a3e19();
        mNextCheck = time + 30000;
    }
}

template class EEAIAStarMachine<EEAIAStarStorage, EEAIAStarPathfindingGoal, EEMap>;
template class EEAIAStarMachine<EEAIAStarBoundedStorage, EEAIAStarBoundedPathGoal, EEMap>;
template class EEAIAStarGraphMachine<EEAIAStarGraphStorage, EEAIAStarPathGraphGoal, EEAIPathSubSector>;
