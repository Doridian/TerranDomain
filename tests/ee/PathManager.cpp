// The path manager (docs/PATHFINDING.md): what it makes of requests and of ways
// that were found. The searches themselves are the test's here (Paths.cpp has the
// real ones): they note what they are asked for and answer at random.
#include "Replace.h"
#include "SmallWorld.h"

#include <stdio.h>

#define private public
#define protected public
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEAIAStarBoundedPathGoal.h"
#include "../../src/ee/EEAIAStarGraphMachine.h"
#include "../../src/ee/EEAIAStarMachine.h"
#include "../../src/ee/EEAIAStarPathGraphGoal.h"
#include "../../src/ee/EEAIAStarPathfindingGoal.h"
#include "../../src/ee/EEAIPathSector.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEAutoPathRequest.h"
#include "../../src/ee/EEGoalQueueContainer.h"
#include "../../src/ee/EEPathManager.h"
#include "../../src/ee/EEPathManagerNode.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGLocation.h"
#undef protected
#undef private

const S32 kSubSectorCount = 20;

static Test *sRun;
static Made<EEAIPathSubSector> sSubSectors[kSubSectorCount];

static void Put(const U2DPoint<S32> &point) { sRun->Put(&point, sizeof(point)); }

static void Put(const std::vector<GE3DPoint> &way)
{
    sRun->Put((U32)way.size());
    for (U32 i = 0; i < way.size(); i++)
        sRun->Put(&way[i], sizeof(GE3DPoint));
}

static void PutUnit(EEComplexUnit *unit)
{
    S32 i;
    for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != unit; i++)
        ;
    sRun->Put(unit == NULL ? -1 : i);
}

// near a tile, so that ways meet; now and then in the middle or on the border of one
static GE3DPoint RandomPlace(S32 x, S32 y)
{
    float inside = sRun->OneIn(3) ? 0.0f : sRun->OneIn(2) ? 0.5f : sRun->RandomFloat(0.0f, 0.9f);
    return GE3DPoint(x + sRun->Random(-1, 2) + inside, y + sRun->Random(-1, 2) + inside, 0.0f);
}

static void MakeWay(std::vector<GE3DPoint> &way, S32 most, S32 x, S32 y)
{
    for (S32 count = sRun->Random(0, most); count > 0; count--)
        way.push_back(RandomPlace(x, y));
}

class FakeBounded : public BoundedMachine {
public:
    FakeBounded() : BoundedMachine(kSearchBounded, sMap) {}
    virtual void FUN_004a4fe1()
    {
        sRun->Put(mID);
        Put(mGoal.mStart);
        Put(mGoal.mGoal);
        Put(mGoal.mUnknown54);
        Put(mTarget);
        sRun->Put(mGoal.mLimit);
        sRun->Put(mGoal.mStepsPerTurn);
        sRun->Put(&mGoal.mBounds, sizeof(mGoal.mBounds));
        sRun->Put(&mBounds, sizeof(mBounds));
        sRun->Put(mGoal.mModifier != NULL);
        sRun->Put(mGoal.mUnknown72);
        mTarget = sRun->OneIn(2) ? mGoal.mGoal : U2DPoint<S32>(sRun->Random(0, 50), sRun->Random(0, 50));
        mGoal.mUnknown2d = sRun->OneIn(2);
        mGoal.mUnknown2a = sRun->OneIn(2);
    }
    virtual void FUN_004a4357(std::vector<GE3DPoint> &way) { MakeWay(way, 12, mX, mY); }
    virtual void FUN_004a4348(std::vector<U2DPoint<S32> > &way) { way.push_back(U2DPoint<S32>(sRun->Random(0, 9), 1)); }
    virtual void FUN_004a4335(std::vector<U2DPoint<S32> > &way, std::vector<U2DPoint<S32> > &tiles)
    {
        way.push_back(U2DPoint<S32>(sRun->Random(0, 9), 2));
        tiles.push_back(U2DPoint<S32>(sRun->Random(0, 9), 3));
    }
    virtual void FUN_004a431b()
    {
        sRun->Put(431);
        mGoal.FUN_0041d5dd();
        mGoal.mUnknown72 = false;
        mGoalNode = NULL;
        mWayNode = NULL;
    }

    S32 mX;                     // where its ways are
    S32 mY;
};

class FakeGraph : public GraphMachine {
public:
    FakeGraph() : GraphMachine(kSearchLand, kSubSectorCount) {}
    virtual void FUN_004a4446(std::vector<S32> &way)
    {
        for (S32 count = sRun->Random(0, 6); count > 0; count--)
            way.push_back(sRun->Random(0, kSubSectorCount - 1));
    }
};

static FakeBounded *sBounded;
static FakeGraph *sGraph;

static void __fastcall NoteUnit(EEAIAStarPathfindingGoalBase *, int, EEComplexUnit *unit) { PutUnit(unit); }

// this side's manager, with the test's machine
static EEPathManager *Manager(Test &t)
{
    static U32 rooms[2][(sizeof(EEPathManager) + 3) / 4];
    EEPathManager *manager = (EEPathManager *)rooms[t.IsOriginal()];
    void (__fastcall *make)(EEPathManager *);
    t.Find("??0EEPathManager@@QAE@XZ", make);
    make(manager);
    sRun = &t;
    sBounded = new FakeBounded;
    sGraph = new FakeGraph;
    manager->mBoundedMachine = sBounded;
    return manager;
}

static void MakeUnits(Test &t)
{
    MakeWorld(t);
    sMap->mSize = t.Random(5, 100);             // no tile is looked at
    for (S32 i = 0; i < kThings; i++) {
        EEComplexUnit *unit = sThings[i];
        unit->mUnitID = i + 100;
        unit->mTileX = t.Random(0, 50);
        unit->mTileY = t.Random(0, 50);
        GETransformation location;
        location.SetX(unit->mTileX + (t.OneIn(2) ? 0.5f : 0.0f));
        location.SetY(unit->mTileY + (t.OneIn(2) ? 0.5f : 0.0f));
        unit->mModel.SetLocation(location);
        sClasses[i]->mCanEnter[0] = t.OneIn(2);
        sClasses[i]->mCanEnter[1] = t.OneIn(2);
        unit->mUnknown347 = t.OneIn(2);
        unit->Reference();
    }
    sBounded->mX = sThings[0]->mTileX;
    sBounded->mY = sThings[0]->mTileY;
}

static U2DPoint<S32> RandomTile(Test &t)
{
    return U2DPoint<S32>(t.OneIn(8) ? t.Random(-5, 120) : t.Random(0, 60), t.OneIn(8) ? t.Random(-5, 120) : t.Random(0, 60));
}

static void __fastcall NoteSteps(EEPathManager *, int, EEAIAStarMachineBase *machine, EEComplexUnit *unit,
                                 const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    PutUnit(unit);
    Put(from);
    Put(to);
    machine->FUN_004a4387(sRun->Random(1, 400));
}

DIFFTEST(SearchBounded, "EEPathManager::FUN_004a189c")
{
    bool (EEPathManager::*search)(EEComplexUnit *, EEMap *, const U2DPoint<S32> &, const U2DPoint<S32> &,
                                  const U2DRectangle<S32> &, std::vector<U2DPoint<S32> > &, U32, S32,
                                  EEAIBoundedPathGoalModifierBase *, std::vector<U2DPoint<S32> > *);
    t.Function(search);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEAIAStarPathfindingGoalBase::FUN_0041d67e", NoteUnit);
    Replace(t, "EEPathManager::FUN_004a0e2f", NoteSteps);
    while (t.Case(20000)) {
        MakeUnits(t);
        U2DRectangle<S32> bounds;
        if (t.OneIn(2)) {
            bounds.SetTop(t.Random(0, 9));
            bounds.SetLeft(t.Random(0, 9));
            bounds.SetBottom(bounds.GetTop() + t.Random(-1, 9));
            bounds.SetRight(bounds.GetLeft() + t.Random(-1, 9));
        }
        std::vector<U2DPoint<S32> > way;
        std::vector<U2DPoint<S32> > tiles;
        way.push_back(U2DPoint<S32>(1, 1));
        EEAIBoundedPathGoalModifierBase *modifier = t.OneIn(3) ? new EEAIBoundedPathGoalModifierBase : NULL;
        t.Put((manager->*search)(t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[0], sMap, RandomTile(t), RandomTile(t), bounds,
                                 way, t.Random(1, 2), t.OneIn(2) ? t.Random(-1, 0) : t.Random(1, 300), modifier,
                                 t.OneIn(2) ? &tiles : NULL));
        if (modifier != NULL)
            modifier->Dereference();
        t.Put(way.size() != 0 ? way.back().GetX() : -1);
        t.Put((U32)way.size());
        t.Put((U32)tiles.size());
    }
}

DIFFTEST(SearchAround, "EEPathManager::FUN_004a1e11")
{
    bool (EEPathManager::*search)(EEComplexUnit *, EEMap *, U32, const U2DPoint<S32> &, const U2DPoint<S32> &,
                                  std::vector<GE3DPoint> &, S32, S32, bool &);
    t.Function(search);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEAIAStarPathfindingGoalBase::FUN_0041d67e", NoteUnit);
    while (t.Case(20000)) {
        MakeUnits(t);
        std::vector<GE3DPoint> way;
        MakeWay(way, 2, 0, 0);
        bool unknown = true;
        t.Put((manager->*search)(sThings[0], sMap, t.Random(1, 2), RandomTile(t), RandomTile(t), way, t.Random(1, 40), 0,
                                 unknown));
        t.Put(unknown);
        Put(way);
    }
}

static void __fastcall NoteDone(EEPathManager *, int, EEPathManagerNode *node)
{
    PutUnit(node->mUnit);
    Put(node->mGoal);
    sRun->Put(node->mMachine == sBounded);
}

DIFFTEST(FirstSteps, "EEPathManager::FUN_004a24e1")
{
    bool (EEPathManager::*search)(EEComplexUnit *, EEMap *, U32, const U2DPoint<S32> &, U2DPoint<S32> &);
    t.Function(search);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEAIAStarPathfindingGoalBase::FUN_0041d67e", NoteUnit);
    Replace(t, "EEPathManager::FUN_004a327e", NoteDone);
    while (t.Case(20000)) {
        MakeUnits(t);
        for (S32 count = t.Random(0, 14); count > 0; count--)
            manager->mSearches.push_back(NULL);
        U2DPoint<S32> to = RandomTile(t);
        t.Put((manager->*search)(sThings[0], sMap, t.Random(1, 2), RandomTile(t), to));
        Put(to);
        t.Put(sThings[0]->mUnknown33e);
        t.Put(sThings[0]->GetReferenceCount());
        while (manager->mSearches.size() != 0)
            manager->mSearches.pop_back();
    }
}

DIFFTEST(AlongWaypoints, "EEPathManager::FUN_004a2034")
{
    void (*goOn)(std::vector<GE3DPoint> &, const std::deque<EEWaypoint> &, EEComplexUnit *);
    t.Function(goOn);
    sRun = &t;
    while (t.Case(20000)) {
        std::vector<GE3DPoint> way;
        std::deque<EEWaypoint> waypoints;
        MakeWay(way, 6, 3, 3);
        for (S32 count = t.Random(0, 6); count > 0; count--) {
            EEWaypoint waypoint;
            waypoint.mLocation = RandomPlace(3, 3);
            waypoints.push_back(waypoint);
        }
        goOn(way, waypoints, NULL);
        Put(way);
    }
}

// ---- a way was found ----

static EEAIAStarNode *sWayNodes[8];

static bool __fastcall AnswerShortcut(EEPathManager *, int, BoundedMachine *machine, EEComplexUnit *unit,
                                      const U2DPoint<S32> &from, const U2DPoint<S32> &to, S32 limit)
{
    PutUnit(unit);
    Put(from);
    Put(to);
    sRun->Put(limit);
    sRun->Put(&machine->mBounds, sizeof(machine->mBounds));
    sRun->Put(machine->mGoal.mModifier != NULL);
    S32 count = sRun->Random(0, 8);
    for (S32 i = 0; i < count; i++) {
        bool isThere = i == 0 && sRun->OneIn(2);
        sWayNodes[i]->mX = isThere ? to.GetX() : sBounded->mX + sRun->Random(-1, 2);
        sWayNodes[i]->mY = isThere ? to.GetY() : sBounded->mY + sRun->Random(-1, 2);
        sWayNodes[i]->mParent = i + 1 < count ? sWayNodes[i + 1] : NULL;
    }
    machine->mGoal.mStorage = machine;
    machine->mGoalNode = count > 0 ? sWayNodes[0] : NULL;
    return sRun->OneIn(2);
}

static void __fastcall NoteStop(EEComplexUnit *unit)
{
    sRun->Put(9770);
    while (unit->mWaypoints.size() != 0)
        unit->mWaypoints.pop_back();
}

static void __fastcall NoteWay(EEComplexUnit *unit, int, std::vector<GE3DPoint> &way, bool isWhole)
{
    PutUnit(unit);
    Put(way);
    sRun->Put(isWhole);
}

static void __fastcall NoteLast(EEComplexUnit *unit) { sRun->Put(332); }
static void __fastcall NoteGoal(EEUnitGoal *, int, EEComplexUnit *unit) { PutUnit(unit); }

static void ReplaceWays(Test &t)
{
    Replace(t, "EEComplexUnit::FUN_005e9770", NoteStop);
    Replace(t, "EEComplexUnit::FUN_005ee4e6", NoteWay);
    Replace(t, "EEComplexUnit::FUN_005ee3d2", NoteLast);
}

static void MakeWaypoints(Test &t, EEComplexUnit *unit)
{
    for (S32 count = t.OneIn(4) ? 0 : t.Random(0, 7); count > 0; count--) {
        EEWaypoint waypoint;
        waypoint.mLocation = RandomPlace(unit->mTileX, unit->mTileY);
        unit->mWaypoints.push_back(waypoint);
    }
}

static void FreeWaypoints(EEComplexUnit *unit)
{
    typedef std::deque<EEWaypoint> Waypoints;
    unit->mWaypoints.~Waypoints();
    memset(&unit->mWaypoints, 0, sizeof(unit->mWaypoints));
}

DIFFTEST(WayFound, "EEPathManager::FUN_004a2b29")
{
    void (EEPathManager::*found)(EEPathManagerNode *);
    static U32 goalVirtuals[0x40];
    static Made<EEUGLocation> goal;
    static Made<EEPathManagerNode> node;
    t.Function(found);
    EEPathManager *manager = Manager(t);
    ReplaceWays(t);
    Replace(t, "EEPathManager::FUN_004a3757", AnswerShortcut);
    S32 i;
    for (i = 0; i < 0x40; i++)
        goalVirtuals[i] = (U32)NoteGoal;
    *(U32 **)(EEUGLocation *)goal = goalVirtuals;
    for (i = 0; i < 8; i++)
        sWayNodes[i] = new EEAIAStarNode(0, 0);
    while (t.Case(40000)) {
        MakeUnits(t);
        EEComplexUnit *unit = sThings[0];
        MakeWaypoints(t, unit);
        unit->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)(EEUGLocation *)goal;
        sBounded->mID = t.OneIn(2) ? kSearchWater : kSearchLand;
        node->mMachine = sBounded;
        node->mUnit = unit;
        (manager->*found)(node);
        t.Put(unit->mUnknown33e);
        t.Put((U32)unit->mWaypoints.size());
        FreeWaypoints(unit);
    }
}

// The unit stands on a tile of its new way, and is to be put on it there. It
// never is, on either side (docs/BUGS.md).
DIFFTEST(CutsOff, "EEPathManager::FUN_004a2214")
{
    bool (EEPathManager::*cut)(EEComplexUnit *, std::vector<GE3DPoint> &);
    t.Function(cut);
    EEPathManager *manager = Manager(t);
    ReplaceWays(t);
    while (t.Case(20000)) {
        std::vector<GE3DPoint> way;
        MakeUnits(t);
        EEComplexUnit *unit = sThings[0];
        MakeWaypoints(t, unit);
        for (S32 i = 0; i < 9; i++)             // from its goal back to where it asked
            way.push_back(GE3DPoint(i + 0.5f, 4.5f, 0.0f));
        GETransformation location;
        location.SetX(way[t.Random(0, 8)].GetX());
        location.SetY(4.5f);
        unit->mModel.SetLocation(location);
        bool isCut = (manager->*cut)(unit, way);
        t.Put(isCut);
        Put(way);
        FreeWaypoints(unit);
    }
}

// ---- a way over the graph was found ----

static void PutGoal(const EEUGLocation *goal)
{
    Put(U2DPoint<S32>((S32)(goal->mLocation.GetX() * 2), (S32)(goal->mLocation.GetY() * 2)));
    sRun->Put(goal->mUnknown1c);
    sRun->Put(goal->mIsForcedMove);
    sRun->Put(goal->mShouldFace);
    sRun->Put(goal->mIsAutoWaypoint);
    sRun->Put((U32)goal->mGroupPathState);
}

static void __fastcall NoteOrder(EEComplexUnit *unit, int, EEUGLocation *goal, bool isFirst, U32 queue)
{
    PutUnit(unit);
    PutGoal(goal);
    sRun->Put(isFirst);
    sRun->Put(queue);
    delete goal;
}

static void __fastcall NoteInsert(EEGoalQueueContainer *queue, int, U32 index, EEUGLocation *goal)
{
    PutGoal(goal);
    sRun->Put(index);
    delete goal;
}

static EEUnitGoal *__fastcall NoteFind(EEComplexUnit *unit) { sRun->Put(567); return NULL; }
static void __fastcall NoteClass(EEUnitClass *, int, EEComplexUnit *unit) { PutUnit(unit); }
static void __fastcall NoteState(EEComplexUnit *, int, S32 state) { sRun->Put(state); }

DIFFTEST(GraphFound, "EEPathManager::FUN_004a26e3")
{
    bool (EEPathManager::*found)(EEComplexUnit *, EEAutoPathRequest *, GraphMachine *);
    static Made<EEAutoPathRequest> request;
    EEAIContinentManager *continents;
    t.Function(found);
    t.Find("DAT_00917bc8", continents);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEComplexUnit::FUN_005f05bd", NoteOrder);
    Replace(t, "EEGoalQueueContainer::FUN_005f5b65", NoteInsert);
    Replace(t, "EEComplexUnit::FUN_005efc7c", NoteFind);
    Replace(t, "EEComplexUnit::FUN_005efc8e", NoteFind);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    static U32 classVirtuals[0x40];
    S32 i;
    for (i = 0; i < 0x40; i++)
        classVirtuals[i] = (U32)NoteClass;
    memset(&continents->mSubSectors, 0, sizeof(continents->mSubSectors));
    for (i = 0; i < kSubSectorCount; i++) {
        sSubSectors[i]->mID = (U16)i;
        continents->mSubSectors.push_back(sSubSectors[i]);
    }
    while (t.Case(40000)) {
        MakeUnits(t);
        for (i = 0; i < kSubSectorCount; i++)
            sSubSectors[i]->mCenter.SetXY(t.Random(0, 60), t.Random(0, 60));
        sGraph->mGoal.mStartSubSector = t.OneIn(4) ? NULL : (EEAIPathSubSector *)sSubSectors[t.Random(0, 9)];
        sGraph->mGoal.mGoalSubSector = sSubSectors[t.Random(0, 9)];
        sGraph->mTargetID = t.OneIn(2) ? sGraph->mGoal.mGoalSubSector->mID : t.Random(0, 9);
        EEComplexUnit *unit = sThings[0];
        *(U32 **)(EEUnitClass *)sClasses[0] = classVirtuals;
        EEUnitGoal *goals[3];
        for (i = 0; i < 3; i++) {
            if (t.OneIn(2)) {
                goals[i] = new EEUGLocation(1.0f, 2.0f, 0.0f, t.OneIn(2), t.OneIn(2), false, 0.0f, t.OneIn(2), 0);
            } else {
                goals[i] = new EEUGAttackUnit(false);
                goals[i]->mUnknown1c = t.OneIn(2);
            }
        }
        if (t.OneIn(4))
            unit->mTile = NULL;
        unit->mGoalQueues.push_back(EEGoalQueueContainer(unit));
        for (i = t.Random(0, 3) - 1; i >= 0; i--)
            unit->mGoalQueues[0].mGoals.push_back(goals[i]);
        unit->mCurrentGoal = t.OneIn(4) ? NULL : goals[t.Random(0, 2)];
        bool isRequest = t.OneIn(3);
        t.Put((manager->*found)(isRequest ? NULL : unit, t.OneIn(6) ? NULL : (EEAutoPathRequest *)request, sGraph));
        t.Put((U32)request->mWay.size());
        for (i = request->mWay.size() - 1; i >= 0; i--)
            Put(request->mWay[i]);
        t.Put(request->mUnknown48);
        t.Put(request->mIsDone);
        request->mIsDone = false;
        while (unit->mGoalQueues[0].mGoals.size() != 0)
            unit->mGoalQueues[0].mGoals.pop_back();
        typedef std::vector<EEGoalQueueContainer> Queues;
        unit->mGoalQueues.~Queues();
        memset(&unit->mGoalQueues, 0, sizeof(unit->mGoalQueues));
        for (i = 0; i < 3; i++) {
            t.Put(goals[i]->mUnknown1d);
            delete goals[i];
        }
    }
    typedef std::vector<U2DPoint<S32> > Tiles;
    request->mWay.~Tiles();
    request.Clear();
}

static bool __fastcall AnswerFound(EEPathManager *, int, EEComplexUnit *unit, EEAutoPathRequest *, GraphMachine *)
{
    PutUnit(unit);
    return sRun->OneIn(2);
}

static void __fastcall NoteRequest(EEPathManager *, int, EEComplexUnit *unit, const U2DPoint<S32> &from,
                                   const U2DPoint<S32> &to, bool isInOneTurn, S32 limit, bool withGraph,
                                   EEAIGraphPathGoalModifierBase *modifier)
{
    PutUnit(unit);
    Put(from);
    Put(to);
    sRun->Put(isInOneTurn);
    sRun->Put(limit);
    sRun->Put(withGraph);
    sRun->Put(modifier == NULL);
}

DIFFTEST(GraphDone, "EEPathManager::FUN_004a2a4c")
{
    bool (EEPathManager::*done)(EEPathManagerNode *);
    static Made<EEPathManagerNode> node;
    t.Function(done);
    EEPathManager *manager = Manager(t);
    ReplaceWays(t);
    Replace(t, "EEPathManager::FUN_004a26e3", AnswerFound);
    Replace(t, "EEPathManager::FUN_004a1aff", NoteRequest);
    while (t.Case(10000)) {
        MakeUnits(t);
        EEComplexUnit *unit = sThings[0];
        EEUGLocation goal(t.RandomFloat(0.0f, 90.0f), t.RandomFloat(0.0f, 90.0f), 0.0f, false, false, false, 0.0f, t.OneIn(2), 0);
        unit->mCurrentGoal = t.OneIn(4) ? NULL : &goal;
        if (t.OneIn(4))
            unit->mTile = NULL;
        node->mUnit = t.OneIn(5) ? NULL : unit;
        t.Put((manager->*done)(node));
        FreeWaypoints(unit);
    }
}

// ---- the limits ----

static EEAIPathSubSector *__fastcall AnswerSubSector(EEAIContinentManager *, int, U32 x, U32 y)
{
    sRun->Put(x);
    sRun->Put(y);
    return sSubSectors[sRun->Random(0, 5)];
}

DIFFTEST(GraphLimit, "EEPathManager::FUN_004a0ce8")
{
    void (EEPathManager::*limit)(GraphMachine *, const U2DPoint<S32> &, const U2DPoint<S32> &);
    t.Function(limit);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEAIContinentManager::FUN_0042c52f", AnswerSubSector);
    while (t.Case(20000)) {
        MakeUnits(t);
        S32 i;
        for (i = 0; i < 6; i++)
            sSubSectors[i]->mKind = i;
        for (i = 0; i < 6; i++)
            sGraph->mGoal.mPassable.mIsPassable[i] = t.OneIn(2);
        sGraph->mGoal.mUnit = t.OneIn(5) ? NULL : (EEComplexUnit *)sThings[0];
        sThings[0]->GetPlayer()->mComputerPlayer = t.OneIn(5) ? NULL : (EEComputerPlayer *)1;
        U2DPoint<S32> to(t.Random(0, 3), t.Random(0, 3));
        for (i = t.Random(0, 6); i > 0; i--) {
            UnitDestination_004a41ab destination;
            destination.mUnit = 100 + t.Random(0, 1);
            destination.mPlace.SetXY(t.Random(0, 3), t.Random(0, 3));
            destination.mTime = sPhysics->mTime - t.Random(0, 6000);
            manager->mDestinations.push_back(destination);
        }
        (manager->*limit)(sGraph, U2DPoint<S32>(t.Random(0, 200), t.Random(0, 3)), to);
        t.Put(sGraph->mGoal.mLimit);
        while (manager->mDestinations.size() != 0)
            manager->mDestinations.pop_back();
    }
    sGraph->mGoal.mUnit = NULL;
}

static EEAIContinent *__fastcall AnswerContinent(EEAIContinentManager *, int, U32 x, U32 y)
{
    sRun->Put(x);
    sRun->Put(y);
    return (EEAIContinent *)sRun->Random(0, 2);
}

static EEAIContinent *__fastcall AnswerContinentAt(EEAIContinentManager *, int, const U2DPoint<S32> &tile)
{
    Put(tile);
    return (EEAIContinent *)sRun->Random(0, 2);
}

DIFFTEST(TileLimit, "EEPathManager::FUN_004a0e2f")
{
    void (EEPathManager::*limit)(EEAIAStarMachineBase *, EEComplexUnit *, const U2DPoint<S32> &, const U2DPoint<S32> &);
    t.Function(limit);
    EEPathManager *manager = Manager(t);
    Replace(t, "EEAIContinentManager::FUN_0042c4c2", AnswerContinentAt);
    Replace(t, "EEAIContinentManager::FUN_0041c537", AnswerContinent);
    while (t.Case(10000)) {
        MakeUnits(t);
        (manager->*limit)(sBounded, sThings[0], U2DPoint<S32>(t.Random(0, 200), t.Random(0, 30)), RandomTile(t));
        t.Put(sBounded->mGoal.mLimit);
    }
}

// ---- where units are sent again and again ----

typedef std::map<U32, EEPathManager::DestinationCounts *> UnitCounts;

DIFFTEST(CountDestinations, "EEPathManager::FUN_004a3a54")
{
    void (EEPathManager::*count)();
    void (EEPathManager::*forget)();
    t.Function(count);
    t.Find("EEPathManager::FUN_004a0c9c", forget);
    EEPathManager *manager = Manager(t);
    while (t.Case(20000)) {
        MakeUnits(t);
        if (t.OneIn(8))
            (manager->*forget)();
        EEWorld::DAT_00918300.mUnknownb98 = t.OneIn(8);
        sPhysics->mTime = t.OneIn(8) ? t.Random(0, 6000) : t.Random(20000, 90000);
        U32 time = sPhysics->mTime;
        for (S32 i = t.Random(0, 12); i > 0; i--) {
            UnitDestination_004a41ab destination;
            destination.mUnit = t.Random(1, 3);
            destination.mPlace.SetXY(t.Random(0, 2), t.Random(0, 1));
            destination.mTime = time;
            time -= t.Random(0, 1200);
            manager->mDestinations.push_back(destination);
        }
        (manager->*count)();
        t.Put((U32)manager->mDestinations.size());
        t.Put((U32)manager->mDestinationCounts.size());
        for (U32 unit = 1; unit <= 3; unit++) {
            UnitCounts::iterator counts = manager->mDestinationCounts.find(unit);
            if (counts == manager->mDestinationCounts.end())
                continue;
            for (S32 x = 0; x <= 2; x++) {
                for (S32 y = 0; y <= 1; y++) {
                    EEPathManager::DestinationCounts::iterator at = (*counts).second->find(U2DPoint<S32>(x, y));
                    t.Put(at == (*counts).second->end() ? 0 : (*at).second);
                }
            }
        }
        while (manager->mDestinations.size() != 0)
            manager->mDestinations.pop_back();
    }
    EEWorld::DAT_00918300.mUnknownb98 = false;
}

DIFFTEST(Dump, "EEPathManager::FUN_004a1065")
{
    void (EEPathManager::*dump)(FILE *);
    EEAIContinentManager *continents;
    static char text[0x10000];
    t.Function(dump);
    t.Find("DAT_00917bc8", continents);
    EEPathManager *manager = Manager(t);
    char name[MAX_PATH];
    sprintf(name, "%sdump.txt", t.EmptyDirectory());
    memset(&continents->mSubSectors, 0, sizeof(continents->mSubSectors));
    while (t.Case(300)) {
        S32 i;
        for (i = t.Random(0, kSubSectorCount); i > 0; i--) {
            sSubSectors[i - 1]->mID = (U16)t.Random(0, 30000);
            sSubSectors[i - 1]->mCenter = RandomTile(t);
            continents->mSubSectors.push_back(t.OneIn(5) ? NULL : (EEAIPathSubSector *)sSubSectors[i - 1]);
        }
        for (i = t.Random(0, 4); i > 0; i--)
            manager->mSearches.push_back(new EEPathManagerNode);
        for (i = t.Random(0, 4); i > 0; i--)
            manager->mGraphSearches.push_back(new EEPathManagerNode);
        FILE *file = fopen(name, "wb");
        (manager->*dump)(file);
        fclose(file);
        file = fopen(name, "rb");
        U32 size = fread(text, 1, sizeof(text), file);
        fclose(file);
        t.Put(size);
        t.Put(text, size);
        for (; manager->mSearches.size() != 0; manager->mSearches.pop_back())
            delete manager->mSearches.back();
        for (; manager->mGraphSearches.size() != 0; manager->mGraphSearches.pop_back())
            delete manager->mGraphSearches.back();
        while (continents->mSubSectors.size() != 0)
            continents->mSubSectors.pop_back();
    }
}

// ---- a unit asks for a way ----

class FakeTiles : public TileMachine {
public:
    FakeTiles() : TileMachine(kSearchLand, sMap) {}
    virtual void FUN_004a4fe1()
    {
        Put(mGoal.mStart);
        Put(mGoal.mGoal);
        Put(mGoal.mUnknown54);
        Put(mTarget);
        sRun->Put(mGoal.mLimit);
        sRun->Put(mGoal.mStepsPerTurn);
        sRun->Put(mNoCorners);
        sRun->Put(mIsRunning);
        mIsRunning = sRun->OneIn(2);
    }
    virtual void FUN_004a431b() { sRun->Put(431); }
    virtual void FUN_004a4387(S32 limit) { mGoal.mLimit = limit; }
};

static FakeTiles *sTileMachine;

static bool __fastcall AnswerGraph(EEPathManager *, int, EEComplexUnit *unit, const U2DPoint<S32> &from,
                                   const U2DPoint<S32> &to, U32 player, U32 id, S32 limit,
                                   EEAIGraphPathGoalModifierBase *modifier, bool isInOneTurn)
{
    PutUnit(unit);
    Put(from);
    Put(to);
    sRun->Put(player);
    sRun->Put(id);
    sRun->Put(limit);
    sRun->Put((U32)modifier);
    sRun->Put(isInOneTurn);
    MakeWaypoints(*sRun, unit);
    return sRun->OneIn(2);
}

static void __fastcall NoteSentTo(EEPathManager *, int, EEComplexUnit *unit, const U2DPoint<S32> &to)
{
    PutUnit(unit);
    Put(to);
}

static void __fastcall NoteCancel(EEPathManager *, int, EEComplexUnit *unit, bool withGraph)
{
    PutUnit(unit);
    sRun->Put(withGraph);
}

static bool __fastcall AnswerFirst(EEPathManager *, int, EEComplexUnit *unit, EEMap *, U32 id, const U2DPoint<S32> &from,
                                   U2DPoint<S32> &to)
{
    PutUnit(unit);
    sRun->Put(id);
    Put(from);
    Put(to);
    to = RandomTile(*sRun);
    return sRun->OneIn(3);
}

static TileMachine *__fastcall GiveTiles(EEPathManager *, int, U32 id, EEMap *map)
{
    sRun->Put(id);
    sRun->Put(map == (EEMap *)sMap);
    return sTileMachine;
}

static void __fastcall NoteFree(EEPathManager *, int, EEAIAStarMachineBase *machine) { sRun->Put(machine == sTileMachine); }

static void __fastcall NoteFound(EEPathManager *, int, EEPathManagerNode *node)
{
    PutUnit(node->mUnit);
    Put(node->mGoal);
    sRun->Put(node->mMachine == sTileMachine);
    sRun->Put(node->mTurns);
}

static bool __fastcall AnswerHuman(EEPlayer *) { return sRun->OneIn(2); }

DIFFTEST(AsksForWay, "EEPathManager::FUN_004a1aff")
{
    void (EEPathManager::*ask)(EEComplexUnit *, const U2DPoint<S32> &, const U2DPoint<S32> &, bool, S32, bool,
                               EEAIGraphPathGoalModifierBase *);
    static U32 playerVirtuals[0x80];
    S32 i;
    t.Function(ask);
    EEPathManager *manager = Manager(t);
    sTileMachine = new FakeTiles;
    for (i = 0; i < 0x80; i++)
        playerVirtuals[i] = (U32)AnswerHuman;
    Replace(t, "EEPathManager::FUN_004a164f", AnswerGraph);
    Replace(t, "EEPathManager::FUN_004a0b53", NoteSentTo);
    Replace(t, "EEPathManager::FUN_004a35aa", NoteCancel);
    Replace(t, "EEPathManager::FUN_004a24e1", AnswerFirst);
    Replace(t, "EEPathManager::FUN_004a13ee", GiveTiles);
    Replace(t, "EEPathManager::FUN_004a0e2f", NoteSteps);
    Replace(t, "EEPathManager::FUN_004a327e", NoteFound);
    Replace(t, "EEPathManager::FUN_004a3414", NoteFree);
    Replace(t, "EEAIAStarPathfindingGoalBase::FUN_0041d67e", NoteUnit);
    while (t.Case(40000)) {
        MakeUnits(t);
        for (i = 0; i < 3; i++)
            *(U32 **)(EEPlayer *)sPlayers[i] = playerVirtuals;
        EEComplexUnit *unit = sThings[0];
        unit->mUnknown2d4 = t.Random(0, 9);
        unit->mUnknown341 = t.OneIn(4);
        unit->mUnknown1cc = t.OneIn(4) ? (EEComplexUnit *)sThings[1] : NULL;
        EEUGLocation goal(t.RandomFloat(0.0f, 90.0f), t.RandomFloat(0.0f, 90.0f), 0.0f, false, false, false, 0.0f, t.OneIn(2), 0);
        unit->mCurrentGoal = t.OneIn(4) ? NULL : &goal;
        U2DPoint<S32> from = RandomTile(t);
        if (t.OneIn(20))
            from.SetX(-10000);
        if (t.OneIn(20))
            from.SetY(-10000);
        sTileMachine->mIsRunning = t.OneIn(2);
        sTileMachine->mNoCorners = false;
        (manager->*ask)(unit, from, RandomTile(t), t.OneIn(2), t.OneIn(2) ? t.Random(-1, 0) : t.Random(1, 300), t.OneIn(2),
                        (EEAIGraphPathGoalModifierBase *)t.Random(0, 1));
        t.Put(unit->mUnknown2d4);
        t.Put((U32)manager->mSearches.size());
        t.Put(unit->GetReferenceCount());
        for (; manager->mSearches.size() != 0; manager->mSearches.pop_back()) {
            NoteFound(manager, 0, manager->mSearches.back());
            manager->mSearches.back()->FUN_004a099f();
        }
        unit->mCurrentGoal = NULL;
        FreeWaypoints(unit);
    }
}

static EEUnit *__fastcall AnswerUnit(EEWorld *, int, U32 id)
{
    sRun->Put(id);
    return id < kThings ? (EEUnit *)(EEComplexUnit *)sThings[id] : NULL;
}

// after loading a game
DIFFTEST(AsksAgain, "EEPathManager::FUN_004a3136")
{
    void (EEPathManager::*ask)(RTSMap *);
    U32 virtuals[2];
    t.Function(ask);
    EEPathManager *manager = Manager(t);
    ReplaceWays(t);
    Replace(t, "RTSWorld::FUN_0053b889", AnswerUnit);
    Replace(t, "EEPathManager::FUN_004a1aff", NoteRequest);
    virtuals[0] = ((U32 *)Original("EEComplexUnit::vftable"))[-1];      // its type is all that's asked for
    while (t.Case(10000)) {
        MakeUnits(t);
        EEUGLocation goal(1.0f, 2.0f, 0.0f, false, false, false, 0.0f, t.OneIn(2), 0);
        EEUGAttackUnit attack(false);
        S32 i;
        for (i = 0; i < kThings; i++) {
            *(U32 **)(EEComplexUnit *)sThings[i] = virtuals + 1;
            sThings[i]->mCurrentGoal = t.OneIn(3) ? NULL : t.OneIn(2) ? (EEUnitGoal *)&goal : &attack;
        }
        for (i = t.Random(0, 5); i > 0; i--)
            manager->mUnknownac.push_back(std::make_pair((U32)t.Random(0, kThings + 1), RandomTile(t)));
        (manager->*ask)((RTSMap *)(EEMap *)sMap);
        t.Put((U32)manager->mUnknownac.size());
    }
}

DIFFTEST(TakesWay, "EEPathManager::FUN_004a32c0")
{
    void (EEPathManager::*take)(EEPathManagerNode *);
    static Made<EEPathManagerNode> node;
    t.Function(take);
    EEPathManager *manager = Manager(t);
    ReplaceWays(t);
    while (t.Case(10000)) {
        MakeUnits(t);
        EEComplexUnit *unit = sThings[0];
        for (S32 i = t.Random(0, 3); i > 0; i--)
            unit->mUnknown194.push_back(RandomTile(t));
        node->mMachine = sBounded;
        node->mUnit = unit;
        (manager->*take)(node);
        t.Put(unit->mUnknown33e);
        t.Put((U32)unit->mUnknown194.size());
        typedef std::vector<U2DPoint<S32> > Tiles;
        unit->mUnknown194.~Tiles();
        memset(&unit->mUnknown194, 0, sizeof(unit->mUnknown194));
    }
}

DIFFTEST(NodeStarts, "EEPathManagerNode::EEPathManagerNode")
{
    static Made<EEPathManagerNode> node;
    static Made<EEAutoPathRequest> request;
    void (__fastcall *make)(void *, int, EEComplexUnit *, EEAIAStarMachineBase *, EEAIAStarGraphMachineBase *, EEAutoPathRequest *);
    t.Function(make);
    Manager(t);
    while (t.Case(1000)) {
        MakeUnits(t);
        request.Clear();
        memset((void *)(EEPathManagerNode *)node, 0xcd, sizeof(EEPathManagerNode));
        make(node, 0, t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0], (EEAIAStarMachineBase *)t.Random(0, 9),
             (EEAIAStarGraphMachineBase *)t.Random(0, 9), t.OneIn(2) ? NULL : (EEAutoPathRequest *)request);
        Put(node->mGoal);
        t.Put((U32)node->mMachine);
        t.Put((U32)node->mGraphMachine);
        t.Put(node->mRequest == (EEAutoPathRequest *)request);
        PutUnit(node->mUnit);
        t.Put(&node->mUnknown20, 0x14);
        t.Put(sThings[0]->GetReferenceCount());
        t.Put(request->GetReferenceCount());
    }
}
