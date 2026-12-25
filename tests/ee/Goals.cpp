// What a unit is to do: the goals' functions that don't match byte for byte.
// What they call that nobody has written yet is replaced here on both sides by
// functions that note what they get and answer at random, so that only
// the goal itself is compared, and the order of its calls.
#include "SmallWorld.h"

#define private public
#include "../../src/ee/EEAIPathArea.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEEvent.h"
#include "../../src/ee/EEGameVariant.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUCBasicCitizen.h"
#include "../../src/ee/EEUGBuildRepair.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEUGLoadGarrison.h"
#include "../../src/ee/EEUGUnloadTransport.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/Passable.h"
#include "../../src/ee/UnitAIWords.h"
#undef private

static Test *sRun;

static void WriteJump(void *from, void *to)
{
    DWORD old;
    VirtualProtect(from, 5, PAGE_EXECUTE_READWRITE, &old);
    *(char *)from = (char)0xe9;
    *(U32 *)((char *)from + 1) = (U32)to - ((U32)from + 5);
}

// A function that nobody has written gives way to one of ours: both sides call
// the original's. The program is always at its own addresses.
static void Replace(U32 address, void *by)
{
    WriteJump((void *)address, by);
}

// One that's written, on this side
static void Replace(Test &t, const char *name, void *by)
{
    void (*function)();
    t.Find(name, function);
    WriteJump((void *)function, by);
}

static void PutUnit(EEUnit *unit)
{
    S32 i;
    for (i = 0; i < kThings && (EEComplexUnit *)sThings[i] != unit; i++)
        ;
    sRun->Put(unit == NULL ? -1 : i);
}

static void PutGoal(EEUnitGoal *goal)
{
    sRun->Put((U32)goal->mKind);
    sRun->Put(goal->mUnknown1c);
}

// NOTED(name): what a member function without an answer gets
static void __fastcall GiveGoal(EEComplexUnit *unit, int, EEUnitGoal *goal, bool now, U32 queue)
{
    sRun->Put("goal");
    PutUnit(unit);
    PutGoal(goal);
    sRun->Put(now);
    sRun->Put(queue);
}

static void __fastcall SetState(EEComplexUnit *unit, int, S32 state)
{
    sRun->Put("state");
    PutUnit(unit);
    sRun->Put(state);
}

static void __fastcall StartState(EEUnitClass *, int, EEComplexUnit *unit)
{
    sRun->Put("start");
    PutUnit(unit);
}

static void __fastcall LookAt(EEComplexUnit *unit, int, EEUnit *other)
{
    sRun->Put("look");
    PutUnit(unit);
    PutUnit(other);
}

static bool __fastcall CanBring(EEComplexUnit *unit, int, EEUnit *other, U32 resource)
{
    sRun->Put("can bring");
    PutUnit(unit);
    PutUnit(other);
    sRun->Put(resource);
    return sRun->OneIn(2);
}

static void Bring(EEComplexUnit *unit, EEComplexUnit *storage)
{
    sRun->Put("bring");
    PutUnit(unit);
    PutUnit(storage);
}

static U32 __fastcall CountGatherers(EEWorld *, int, EEUnit *resource)
{
    sRun->Put("gatherers");
    PutUnit(resource);
    return sRun->Random(0, 3);
}

static U32 UnitsAround(GE2DPoint center, float radius, std::vector<EEComplexUnit *> &units)
{
    sRun->Put("around");
    sRun->Put(center.GetX());
    sRun->Put(center.GetY());
    sRun->Put(radius);
    U32 count = sRun->Random(0, kThings);
    for (U32 i = 0; i < count; i++)
        units.push_back((EEComplexUnit *)sThings[i]);
    return count;
}

// The goals' units are whole enough to be counted and to be cast
static void MakeUnits(Test &t)
{
    static void *kinds[] = { Original("EEUCBasicCitizen::vftable"), Original("EEUCBuilding::vftable") };
    static void *player = Original("EEPlayer::vftable");
    static void *complexUnit = Original("EEComplexUnit::vftable");
    static Made<EETechTree> sTree;
    static const S32 sIndices[] = { 7, 35, 41, 42, 52, 698 };
    S32 i;

    sRun = &t;
    MakeWorld(t);
    for (i = 0; i < 3; i++) {
        *(void **)(EEPlayer *)sPlayers[i] = player;
        sPlayers[i]->mTechTree = sTree;
    }
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];
        *(void **)(EEUnitClass *)sClasses[i] = kinds[i == 0 ? 0 : t.Random(0, 1)];
        sClasses[i]->mIndex = sIndices[t.Random(0, 5)];
        sClasses[i]->mTech = t.Random(0, 14);
        sClasses[i]->mFamily = t.OneIn(3) ? t.Random(17, 18) : 3;
        sClasses[i]->mUnknown619 = t.OneIn(6);
        *(void **)thing = complexUnit;
        ((U32 *)thing)[1] = 1000;               // references
        thing->mComplexUnit = thing;
        thing->mTileX = t.Random(0, kSize - 1);
        thing->mTileY = t.Random(0, kSize - 1);
        thing->mIsValid = !t.OneIn(5);
        thing->mUnknown338 = RandomBool(t);
        thing->mHitPoints = t.Random(-1, 4);
        thing->mCurrentPhysicsAction = t.Random(0, 2);
        EEUnitClass::DAT_009418a0[sClasses[i]->mIndex] = sClasses[i];
    }
}

static EETechTreeNode *__fastcall NoNode(EETechTreeEpoch *, int, S32 id)
{
    return NULL;
}

static float __fastcall MeshHeight(void *, int, float x, float y)
{
    sRun->Put(x);
    sRun->Put(y);
    return 1.5f;
}

static void ReplaceOrders(Test &t)
{
    Replace(*(U32 *)0x0082327c, MeshHeight);    // the imported GETerrainMesh::GetMeshZ
    Replace(0x005f05bd, GiveGoal);
    Replace(0x005efcf0, SetState);
    Replace(0x005fec13, StartState);     // slot 74 of a citizen
    Replace(0x00636262, UnitsAround);
    Replace(0x005e911a, CanBring);
    Replace(0x0052e5f7, CountGatherers);
    Replace(0x0062f4d3, Bring);
    Replace(t, "EETechTreeEpoch::FUN_005bdfc1", NoNode);
    Replace(0x005f007a, LookAt);
}

DIFFTEST(BuildNext, "FUN_0060c407")
{
    bool (*next)(EEComplexUnit *, EEUnit *);
    t.Function(next);
    ReplaceOrders(t);
    while (t.Case(5000)) {
        MakeUnits(t);
        for (S32 i = 1; i < kThings; i++)
            if (t.OneIn(2))
                sThings[i]->mPlayer = sThings[0]->mPlayer;
        t.Put(next(sThings[0], (EEComplexUnit *)sThings[t.Random(1, 3)]));
    }
}

static bool sUnlimited;

DIFFTEST(BuildAmount, "EEUGBuildRepair::FUN_0060bf56")
{
    S32 (EEUGBuildRepair::*amount)(EEComplexUnit *, bool);
    static Made<EEUGBuildRepair> sGoal;
    static Made<EETechTreeNode> sNode;
    static Made<TechData_005bd8cf> sData;
    void *vftable = Original("EETechTreeNode::vftable");
    t.Function(amount);
    while (t.Case(20000)) {
        MakeUnits(t);
        EEComplexUnit *unit = sThings[0];
        EEComplexUnit *target = sThings[1];
        sGoal.Clear();
        *(void **)(EETechTreeNode *)sNode = vftable;
        sNode->mData = sData;
        sData->mTimeMs = t.Random(1, 100000);
        sGoal->mTargetUnit = target;
        sGoal->mTargetTechTreeNode = sNode;
        sGoal->mConstructionWorkerCountIncremented = RandomBool(t);
        sGoal->mFirstTickAdjustmentMade = RandomBool(t);
        sGoal->mAmountAddedToFirstTick = t.Random(0, 50);
        if (t.OneIn(4))
            target->mUnknown1cc = sThings[2];
        for (S32 i = 0; i < 3; i++) {
            sThings[i]->mUnknown274 = t.Random(0, 5);
            sThings[i]->mHitPoints = t.Random(0, 500);
            sUpgrades[i]->mHitPoints = t.Random(1, 1000);
            sUpgrades[i]->mUnknown94 = t.RandomFloat(0.1f, 3.0f);
            sUpgrades[i]->mRepairRate = t.Random(0, 50);
            sUpgrades[i]->mWorkRate = t.Random(1, 5000);
        }
        unit->GetPlayer()->mUnknownb41 = t.OneIn(4);
        bool isAsking = RandomBool(t);
        if (!isAsking && target->GetFirstPart()->mUnknown274 == 0)
            target->GetFirstPart()->mUnknown274 = 1;
        t.Put((sGoal->*amount)(unit, isAsking));
        t.Put((EEUGBuildRepair *)sGoal, sizeof(EEUGBuildRepair));
    }
}

static void __fastcall NoteEvent(EEPPlayerEventList *events, int, const U2DPoint<S32> &where, S32 kind, EEPlayer *player, S32 value, bool isNew)
{
    sRun->Put("event");
    sRun->Put((U32)events);
    sRun->Put(where.GetX());
    sRun->Put(where.GetY());
    sRun->Put(kind);
    sRun->Put(player->mPlayerNumber);
    sRun->Put(value);
    sRun->Put(isNew);
}

DIFFTEST(BuildEvent, "EEUGBuildRepair::FUN_0060ca22")
{
    void (EEUGBuildRepair::*tell)();
    static Made<EEUGBuildRepair> sGoal;
    t.Function(tell);
    Replace(0x0055eda6, NoteEvent);
    while (t.Case(1000)) {
        MakeUnits(t);
        sGoal->mTargetUnit = (EEComplexUnit *)sThings[1];
        sGoal->mPlayer = sPlayers[t.Random(0, 2)];
        sGoal->mIsRepair = RandomBool(t);
        (sGoal->*tell)();
    }
}

DIFFTEST(BuildReplaced, "EEUGBuildRepair::FUN_0060b931")
{
    void (EEUGBuildRepair::*replace)(EEComplexUnit *, EEComplexUnit *, EEComplexUnit *);
    static Made<EEUGBuildRepair> sGoal;
    t.Function(replace);
    while (t.Case(5000)) {
        MakeUnits(t);
        EEComplexUnit *target = sThings[t.Random(0, 1)];
        sGoal->mTargetUnit = t.OneIn(8) ? NULL : target;
        if (t.OneIn(8))
            target->mComplexUnit = NULL;
        sGoal->mPlayer = sPlayers[t.Random(0, 2)];
        (sGoal->*replace)(sThings[t.Random(0, 1)], sThings[t.Random(2, 3)], sThings[4]);
        PutUnit(sGoal->mTargetUnit);
        for (S32 i = 0; i < 4; i++)
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
    }
}

// --- gathering

static Made<EEUGGather> sGather;
static RTSTileUnit sMoreNodes[kThings * 2];

// most units stand on tiles, in their lists, some on two
static void FillTiles(Test &t)
{
    for (S32 i = 0; i < kThings * 2; i++) {
        if (t.OneIn(4))
            continue;
        RTSTile *tile = sTiles[t.Random(0, 3) * kSize + t.Random(0, 3)];
        sMoreNodes[i].mUnit = t.OneIn(8) ? NULL : (EEComplexUnit *)sThings[i % kThings];
        sMoreNodes[i].mNext = tile->mFirstUnit;
        tile->mFirstUnit = &sMoreNodes[i];
    }
}

static void MakeGather(Test &t)
{
    MakeUnits(t);
    FillTiles(t);
    sGather.Clear();
    sGather->mResourceTarget = (EEComplexUnit *)sThings[1];
    sGather->mStorageTarget = sThings[2];
    sGather->mIsGathering = RandomBool(t);
    sGather->mIsWaiting = RandomBool(t);
    sGather->mUnknown1c = RandomBool(t);
    sGather->mWaitingArea = GE3DPoint(t.RandomFloat(-1.0f, 9.0f), t.RandomFloat(-1.0f, 9.0f), 0.0f);
}

static void PutGather()
{
    PutUnit(sGather->mResourceTarget);
    PutUnit(sGather->mStorageTarget);
    sRun->Put(sGather->mIsGathering);
    sRun->Put(sGather->mIsWaiting);
    sRun->Put(sGather->mWaitingArea.GetX());
    sRun->Put(sGather->mWaitingArea.GetY());
    sRun->Put(sGather->mWaitingArea.GetZ());
    for (S32 i = 0; i < kThings; i++) {
        sRun->Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
        sRun->Put(sThings[i]->mCurrentPhysicsAction);
        sRun->Put(sThings[i]->mResourceAmount);
        sRun->Put(sThings[i]->mUnknown2b8);
    }
}

static void PutTile(const U2DPoint<S32> &tile)
{
    sRun->Put(tile.GetX());
    sRun->Put(tile.GetY());
}

static void AddTiles(std::vector<U2DPoint<S32> > &tiles)
{
    // no two alike, and no two as far from where the units stand
    static const S32 sPlaces[][2] = { { 0, 0 }, { 1, 0 }, { 2, 1 }, { 3, 3 }, { -1, 5 }, { 8, 2 }, { 7, 9 }, { 1, 2 } };
    for (S32 i = 0; i < 8; i++)
        if (sRun->OneIn(2))
            tiles.push_back(U2DPoint<S32>(sPlaces[i][0], sPlaces[i][1]));
}

static void Sides(S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    sRun->Put("sides");
    sRun->Put(x);
    sRun->Put(y);
    sRun->Put(size);
    AddTiles(tiles);
}

static void Corners(bool isAll, S32 x, S32 y, S32 size, std::vector<U2DPoint<S32> > &tiles)
{
    sRun->Put(isAll);
    Sides(x, y, size, tiles);
}

static void TilesAround(EEUnit *unit, std::vector<U2DPoint<S32> > &tiles)
{
    PutUnit(unit);
    AddTiles(tiles);
}

static bool __fastcall CanStandWith(EEUnit *unit, int, EEUnit *other)
{
    sRun->Put("with");
    PutUnit(unit);
    PutUnit(other);
    return sRun->OneIn(2);
}

DIFFTEST(GatherRoom, "EEUGGather::FUN_00610e56")
{
    bool (EEUGGather::*hasRoom)(EEComplexUnit *, EEUnit *);
    static DbWorldRow sRows[30];
    t.Function(hasRoom);
    ReplaceOrders(t);
    Replace(0x00630c3b, Sides);
    Replace(0x00631425, Corners);
    Replace(0x005ec317, CanStandWith);      // through the units' original table
    while (t.Case(10000)) {
        MakeGather(t);
        ((DbWorldRow **)&DAT_00917bb0.mRows)[1] = sRows;
        ((DbWorldRow **)&DAT_00917bb0.mRows)[2] = sRows + 30;
        sRows[22].field_10 = t.Random(0, 30);
        for (S32 i = 0; i < kThings; i++)
            if (t.OneIn(2))
                sClasses[i]->mClassType = kClassAirplane;
        t.Put((sGather->*hasRoom)(sThings[0], (EEComplexUnit *)sThings[1]));
    }
    ((U32 *)&DAT_00917bb0.mRows)[1] = 0;
    ((U32 *)&DAT_00917bb0.mRows)[2] = 0;
}

DIFFTEST(GatherToStorage, "EEUGGather::FUN_00610a3d")
{
    void (EEUGGather::*go)(EEComplexUnit *);
    t.Function(go);
    ReplaceOrders(t);
    while (t.Case(5000)) {
        MakeGather(t);
        for (S32 i = 1; i < kThings; i++) {
            if (t.OneIn(2))
                sThings[i]->mPlayer = sThings[0]->mPlayer;
            if (t.OneIn(2))
                sThings[i]->mUnknown340 = false;
        }
        if (t.OneIn(8))
            sGather->mResourceTarget = NULL;
        sUpgrades[0]->mLineOfSight = t.RandomFloat(1.0f, 9.0f);
        (sGather->*go)(sThings[0]);
        PutGather();
    }
}

static Made<EEAIPathSubSector> sSectors[3];
static Made<EEAIPathArea> sAreas[3];

static EEAIPathSubSector *__fastcall SectorOf(EEAIContinentManager *, int, U32 x, U32 y)
{
    sRun->Put(x);
    sRun->Put(y);
    return sSectors[(x + y) % 3];
}

static void *__fastcall RegionOf(EEAIContinentManager *, int, const U2DPoint<S32> &)
{
    static U32 region[0x20];
    return region;
}

static bool __fastcall IsNeighbour(EEAIPathSubSector *sector, int, EEAIPathSubSector *other)
{
    sRun->Put((U32)((char *)other - (char *)sector));
    return sRun->OneIn(2);
}

static void __fastcall WhereItCanGo(EEUnitClass *, int, EEUnit *unit, Passable_0061e60c &passable)
{
    PutUnit(unit);
    for (S32 i = 0; i < 17; i++)
        passable.mIsPassable[i] = sRun->OneIn(2);
}

static bool CanStand(EEComplexUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, bool a, S32 toX, S32 toY, bool b,
                     GE3DPoint *location)
{
    sRun->Put("stand");
    PutUnit(unit);
    sRun->Put(unitClass == unit->mClass);
    sRun->Put(x);
    sRun->Put(y);
    sRun->Put(a);
    sRun->Put(toX);
    sRun->Put(toY);
    sRun->Put(b);
    *location = GE3DPoint(sRun->RandomFloat(0.0f, 9.0f), sRun->RandomFloat(0.0f, 9.0f), 5.0f);
    return sRun->OneIn(3);
}

DIFFTEST(GatherWaitingArea, "EEUGGather::FUN_0060fe7e")
{
    bool (EEUGGather::*find)(EEComplexUnit *);
    t.Function(find);
    Replace(0x00636734, TilesAround);
    Replace(0x0042c52f, SectorOf);
    Replace(0x00425fd4, RegionOf);
    Replace(0x0041e7c3, IsNeighbour);
    Replace(0x0061e60c, WhereItCanGo);
    Replace(0x0062bfca, CanStand);
    while (t.Case(10000)) {
        MakeGather(t);
        S32 i;
        for (i = 0; i < 3; i++)
            sSectors[i]->mKind = t.Random(0, 16);
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mHeight = t.RandomFloat(-1.0f, 3.0f);
        sThings[0]->mModel.mLocation.SetPosition(GE3DPoint(0.3f, 0.1f, 0.0f));
        t.Put((sGather->*find)(sThings[0]));
        PutGather();
    }
}

static bool IsReachable(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location)
{
    PutUnit(unit);
    PutUnit(target);
    return sRun->OneIn(3);
}

static EEAIPathArea *__fastcall AreaOf(EEAIContinentManager *, int, const U2DPoint<S32> &tile)
{
    PutTile(tile);
    S32 area = (tile.GetX() + 2 * tile.GetY()) & 3;
    return area == 3 ? NULL : (EEAIPathArea *)sAreas[area];
}

static void __fastcall Line(const U2DPoint<S32> *from, int, const U2DPoint<S32> &to, float width,
                            std::vector<U2DPoint<S32> > &tiles)
{
    PutTile(*from);
    PutTile(to);
    sRun->Put(width);
    AddTiles(tiles);
}

static bool __fastcall CanGather(EEUnit *resource, int, EEUnit *from, U32 x, U32 y, bool isKnown, bool evenIfEmpty)
{
    PutUnit(resource);
    PutUnit(from);
    sRun->Put(x);
    sRun->Put(y);
    sRun->Put(isKnown);
    sRun->Put(evenIfEmpty);
    return !sRun->OneIn(4);
}

static bool __fastcall CanReach(EEUCBasicCitizen *citizen, int, EEComplexUnit *unit, EEUnit *resource)
{
    sRun->Put("reach");
    sRun->Put(citizen != NULL);
    PutUnit(unit);
    PutUnit(resource);
    return !sRun->OneIn(4);
}

DIFFTEST(GatherToResource, "EEUGGather::FUN_006106f9")
{
    void (EEUGGather::*go)(EEComplexUnit *);
    static EEAIPathArea *areas[3];
    t.Function(go);
    ReplaceOrders(t);
    Replace(0x0063286b, IsReachable);
    Replace(0x00425cc3, AreaOf);
    Replace(0x004ea51e, Line);
    Replace(t, "EEUnit::FUN_00616255", CanGather);
    Replace(0x005ffe43, CanReach);
    ((EEAIPathArea ***)&DAT_00917bc8.mPathAreas)[1] = areas;
    ((EEAIPathArea ***)&DAT_00917bc8.mPathAreas)[2] = areas + 3;
    while (t.Case(20000)) {
        MakeGather(t);
        S32 i;
        for (i = 0; i < 3; i++) {
            sAreas[i]->mNumber = (U16)i;
            sAreas[i]->mUnknown1c = t.Random(1, 4);
            areas[i] = t.OneIn(8) ? NULL : (EEAIPathArea *)sAreas[i];
        }
        for (i = 0; i < kThings; i++) {
            if (t.OneIn(2))
                sThings[i]->mPlayer = sThings[0]->mPlayer;
            if (t.OneIn(2))
                sThings[i]->mResource = 3;
            if (t.OneIn(2))
                sClasses[i]->mIndex = 0xc2;         // FUN_00404aee says yes
        }
        if (t.OneIn(6)) {
            sThings[1]->mTileX = sThings[0]->mTileX;
            sThings[1]->mTileY = t.OneIn(2) ? sThings[0]->mTileY : 1;
        }
        sUpgrades[0]->mLineOfSight = t.RandomFloat(1.0f, 9.0f);
        (sGather->*go)(sThings[0]);
        PutGather();
    }
    ((U32 *)&DAT_00917bc8.mPathAreas)[1] = 0;
    ((U32 *)&DAT_00917bc8.mPathAreas)[2] = 0;
}

static bool __fastcall YesOrNo(EEUnitGoal *, int, EEComplexUnit *unit)
{
    sRun->Put("asks");
    PutUnit(unit);
    return sRun->OneIn(2);
}

static bool __fastcall HasRoom(EEUGGather *, int, EEComplexUnit *unit, EEUnit *resource)
{
    sRun->Put("room");
    PutUnit(unit);
    PutUnit(resource);
    return !sRun->OneIn(4);
}

static U32 __fastcall HasState(EEUnitClass *, int, S32 state)
{
    sRun->Put(state);
    return sRun->Random(0, 1);
}

DIFFTEST(GatherToWait, "EEUGGather::FUN_00610bb6")
{
    void (EEUGGather::*go)(EEComplexUnit *);
    t.Function(go);
    ReplaceOrders(t);
    Replace(t, "EEUGGather::FUN_0060fe7e", YesOrNo);
    Replace(t, "EEUGGather::FUN_00610e56", HasRoom);
    Replace(t, "EEUnitClass::FUN_00622017", HasState);
    while (t.Case(20000)) {
        MakeGather(t);
        sThings[0]->mModel.mLocation.SetPosition(
            GE3DPoint(t.RandomFloat(-9.0f, 18.0f), t.RandomFloat(-9.0f, 18.0f), 0.0f));
        (sGather->*go)(sThings[0]);
        PutGather();
    }
}

static void __fastcall Damage(EEUnit *unit, int, EEUnit *attacker, S32 damage, U32 player, S32 kind)
{
    sRun->Put("damage");
    PutUnit(unit);
    PutUnit(attacker);
    sRun->Put(damage);
    sRun->Put(player);
    sRun->Put(kind);
    unit->mHitPoints = sRun->Random(0, 1);
}

static void __fastcall Animate(EEComplexUnit *unit, int, U32 animation, S32 time, bool now)
{
    sRun->Put("animate");
    PutUnit(unit);
    sRun->Put(animation);
    sRun->Put(time);
    sRun->Put(now);
}

static void __fastcall Take(EEUnit *unit, int, S32 amount)
{
    sRun->Put("take");
    PutUnit(unit);
    sRun->Put(amount);
}

static void __fastcall Get(EEUnit *unit, int, S32 amount)
{
    sRun->Put("get");
    PutUnit(unit);
    sRun->Put(amount);
}

static void __fastcall Turn(EEUnit *unit, int, EEUnit *by)
{
    sRun->Put("turn");
    PutUnit(unit);
    PutUnit(by);
}

static S32 KindOf(EEUnit *resource)
{
    PutUnit(resource);
    return sRun->Random(0, 6);
}

DIFFTEST(GatherTick, "EEUGGather::FUN_0060d7a5")
{
    void (EEUGGather::*tick)(EEComplexUnit *);
    static Made<EEGameVariant> sVariants[2];
    static EEGameVariant *variants[2];
    t.Function(tick);
    ReplaceOrders(t);
    Replace(0x006172bc, Damage);            // through the units' original table
    Replace(0x005efd6d, Animate);
    Replace(t, "EEUnit::FUN_0061724d", Take);
    Replace(t, "EEUnit::FUN_0061624b", Get);
    Replace(t, "EEUnit::FUN_00617841", Turn);
    Replace(0x005f0224, LookAt);
    Replace(0x00636c96, KindOf);
    U32 *table;
    t.Find("EEGameVariant::DAT_008cf528", table);
    table[1] = (U32)variants;
    table[2] = (U32)(variants + 2);
    while (t.Case(20000)) {
        S32 i;
        MakeGather(t);
        for (i = 0; i < 2; i++) {
            variants[i] = sVariants[i];
            sVariants[i]->mField_c4 = t.RandomFloat(0.1f, 3.0f);
        }
        EEWorld::DAT_00918300.mGameVariant = t.Random(0, 1);
        if (t.OneIn(10))
            sGather->mResourceTarget = NULL;
        sThings[0]->mAnimation = t.Random(9, 12);
        sThings[1]->mHitPoints = t.Random(0, 3);
        if (t.OneIn(2))
            sClasses[1]->mClassType = kClassLand;
        sUpgrades[0]->mAttack = t.RandomFloat(0.0f, 9.0f);
        for (i = 0; i < 7; i++)
            sUpgrades[0]->mTimes[i] = t.Random(0, 10000);
        (sGather->*tick)(sThings[0]);
        PutGather();
    }
    table[1] = 0;
    table[2] = 0;
}

// --- triggers

static bool IsWallBetween(EEComplexUnit *unit, EEUnit *target, S32 *x, S32 *y, S32 *z)
{
    PutUnit(unit);
    PutUnit(target);
    *x = *y = *z = 77;
    return sRun->OneIn(2);
}

static U16 __fastcall AreaNumber(EEAIContinentManager *, int, U32 x, U32 y)
{
    sRun->Put(x);
    sRun->Put(y);
    return (U16)sRun->Random(0, 1);
}

static float PathCost(EEComplexUnit *unit, const U2DPoint<S32> &tile, S32 most, bool a)
{
    PutUnit(unit);
    PutTile(tile);
    sRun->Put(most);
    sRun->Put(a);
    return sRun->OneIn(2) ? 10000.0f : 9999.0f;
}

DIFFTEST(GatherTriggers, "EEUGGather::FUN_0062871e")
{
    bool (EEUGGather::*is)(EEComplexUnit *, U32);
    static const U32 sTriggers[] = {
        kTriggerBlockedByWall, kTriggerResourceCapacityFilled, kTriggerResourceCapacityEmpty, kTriggerNewResourceFound,
        kTriggerResourceDepleted, kTriggerResourceInRange, kTriggerStorageInRange, kTriggerStorageFound,
        kTriggerStorageDestroyed, kTriggerResourceAccessible, kTriggerWaitingAreaInRange, kTriggerResourceTargetIsTree,
        kTriggerOpenPositionAvailable, kTriggerImAFarmer, kTriggerFarmNotFound, kTriggerCanUseThisTileAsWaitingArea,
        kTriggerGoalIsResource, kTriggerGoalIsStorage, kTriggerGoalIsWaitingArea, kTriggerCannotPathToTarget,
    };
    static const char *const sAsks[] = {
        "EEUGGather::FUN_006111be", "EEUGGather::FUN_0061137e", "EEUGGather::FUN_0060fa29",
    };
    S32 i;
    t.Function(is);
    for (i = 0; i < 3; i++)
        Replace(t, sAsks[i], YesOrNo);
    Replace(t, "EEUGGather::FUN_00610e56", HasRoom);
    Replace(t, "EEUnitGoal::FUN_0062871e", HasRoom);
    Replace(0x00637f5a, IsWallBetween);
    Replace(0x00412f4c, AreaNumber);
    Replace(0x005ffe43, CanReach);
    Replace(0x00635924, PathCost);
    while (t.Case(20000)) {
        MakeGather(t);
        if (t.OneIn(5))
            sGather->mResourceTarget = NULL;
        if (t.OneIn(5))
            sGather->mStorageTarget = NULL;
        if (t.OneIn(2)) {
            sThings[0]->mTileX = (S32)(sGather->mWaitingArea.GetX() + 1.0f) - 1;
            sThings[0]->mTileY = (S32)(sGather->mWaitingArea.GetY() + 1.0f) - 1;
        }
        // any number near those, too, but not what the base would look at
        U32 trigger = sTriggers[t.Random(0, 19)];
        if (t.OneIn(3))
            sClasses[0]->mClassType = t.OneIn(2) ? kClassNavalCitizen : kClassLandCitizen;
        t.Put(trigger);
        t.Put((sGather->*is)(sThings[0], trigger));
    }
}

// --- building

static Made<EEUGBuildRepair> sBuild;

static void MakeBuild(Test &t)
{
    MakeUnits(t);
    sBuild.Clear();
    sBuild->mTargetUnit = (EEComplexUnit *)sThings[1];
    sBuild->mPlayer = sPlayers[0];
    sBuild->mIsRepair = RandomBool(t);
    sBuild->mUnknown1c = RandomBool(t);
}

static bool GoOn(EEComplexUnit *unit, EEUnit *target)
{
    sRun->Put("go on");
    PutUnit(unit);
    PutUnit(target);
    return sRun->OneIn(2);
}

static bool Farm(EEComplexUnit *unit, EEComplexUnit *granary)
{
    sRun->Put("farm");
    PutUnit(unit);
    PutUnit(granary);
    return sRun->OneIn(2);
}

static bool Gather(EEComplexUnit *unit, EEComplexUnit *storage)
{
    sRun->Put("gather");
    PutUnit(unit);
    PutUnit(storage);
    return sRun->OneIn(2);
}

static EEUnit *__fastcall NextBuilding(EEPlayer *player, int, EEComplexUnit *unit)
{
    sRun->Put(player->mPlayerNumber);
    PutUnit(unit);
    return sRun->OneIn(4) ? NULL : (EEComplexUnit *)sThings[3];
}

DIFFTEST(BuildDone, "EEUGBuildRepair::FUN_0060d36c")
{
    void (EEUGBuildRepair::*done)(EEComplexUnit *);
    t.Function(done);
    ReplaceOrders(t);
    Replace(t, "FUN_0060c407", GoOn);
    Replace(t, "FUN_0060c52e", Farm);
    Replace(t, "FUN_0060c634", Gather);
    Replace(0x00556490, NextBuilding);
    while (t.Case(20000)) {
        MakeBuild(t);
        if (t.OneIn(10))
            sBuild->mTargetUnit = NULL;
        if (t.OneIn(10))
            sThings[1]->mComplexUnit = NULL;
        sClasses[1]->mIsInSet9 = t.OneIn(4);
        sClasses[1]->mUnknown61e = t.OneIn(3);
        sClasses[1]->mField_338 = t.Random(0, 1);
        sClasses[1]->mField_198 = t.Random(0, 9);      // what FUN_00404aee looks at
        (sBuild->*done)(sThings[0]);
    }
}

static bool __fastcall Ask(EEUGBuildRepair *, int)
{
    sRun->Put("ask");
    return sRun->OneIn(2);
}

static void __fastcall ClearSite(EEUGBuildRepair *, int, EEComplexUnit *unit)
{
    sRun->Put("clear");
    PutUnit(unit);
}

static S32 __fastcall Amount(EEUGBuildRepair *, int, EEComplexUnit *unit, bool isAsking)
{
    PutUnit(unit);
    sRun->Put(isAsking);
    return sRun->Random(0, 9);
}

static bool __fastcall CanPay(EEPlayer *player, int, S32 technology, S32 a, S32 b, S32 c, S32 d, S32 e)
{
    sRun->Put(player->mPlayerNumber);
    sRun->Put(technology);
    sRun->Put(a);
    sRun->Put(b & 0xff);
    sRun->Put(c & 0xff);
    sRun->Put(d);
    sRun->Put(e);
    return sRun->OneIn(2);
}

static bool __fastcall CanRepair(EEPlayer *player, int, EEUnit *unit, EEUnit *by, S32 hitPoints)
{
    sRun->Put(player->mPlayerNumber);
    PutUnit(unit);
    PutUnit(by);
    sRun->Put(hitPoints);
    return sRun->OneIn(2);
}

DIFFTEST(BuildTriggers, "EEUGBuildRepair::FUN_0062871e")
{
    bool (EEUGBuildRepair::*is)(EEComplexUnit *, U32);
    static const U32 sTriggers[] = {
        kTriggerBuildingDestroyed, kTriggerBuildingRepaired, kTriggerRepairSiteInRange, kTriggerBuildSiteClear,
        kTriggerBuildSiteVisible, kTriggerBuildSiteValid, kTriggerBuildingNotPaidFor, kTriggerGoalIsBuild,
        kTriggerCannotAffordRepair, kTriggerRepairIsSpecialUnit, kTriggerFarmNotFound,
    };
    t.Function(is);
    Replace(t, "EEUGBuildRepair::FUN_0060bd19", YesOrNo);
    Replace(t, "EEUGBuildRepair::FUN_0060bc54", YesOrNo);
    Replace(t, "EEUGBuildRepair::FUN_0060c927", YesOrNo);
    Replace(t, "EEUGBuildRepair::FUN_0060ced6", Ask);
    Replace(t, "EEUGBuildRepair::FUN_0060d12a", Ask);
    Replace(t, "EEUGBuildRepair::FUN_0060d4d0", ClearSite);
    Replace(t, "EEUGBuildRepair::FUN_0060bf56", Amount);
    Replace(t, "EEUnitGoal::FUN_0062871e", HasRoom);
    Replace(0x0055574d, CanPay);
    Replace(0x00556854, CanRepair);
    while (t.Case(15000)) {
        MakeBuild(t);
        U32 trigger = sTriggers[t.Random(0, 10)];
        // for the two that need it, the building is there
        if (t.OneIn(5) && trigger != kTriggerBuildingNotPaidFor && trigger != kTriggerCannotAffordRepair)
            sBuild->mTargetUnit = NULL;
        if (t.OneIn(3))
            sThings[1]->mUnknown1cc = sThings[2];
        sThings[0]->mModel.mLocation.SetPosition(
            GE3DPoint(t.RandomFloat(0.0f, 6.0f), t.RandomFloat(0.0f, 6.0f), t.RandomFloat(0.0f, 2.0f)));
        sBuild->mTargetCenter = GE3DPoint(t.RandomFloat(0.0f, 6.0f), t.RandomFloat(0.0f, 6.0f), 0.0f);
        sUpgrades[0]->mLineOfSight = t.RandomFloat(1.0f, 5.0f);
        t.Put(trigger);
        t.Put((sBuild->*is)(sThings[0], trigger));
    }
}

// --- transports and garrisons

static void __fastcall FindUnloadTile(EEUGUnloadTransport *, int)
{
    sRun->Put("find");
}

DIFFTEST(UnloadStart, "EEUGUnloadTransport::FUN_00628690")
{
    void (EEUGUnloadTransport::*start)(EEComplexUnit *);
    static Made<EEUGUnloadTransport> sGoal;
    static EEComplexUnit *passengers[3];
    t.Function(start);
    ReplaceOrders(t);
    Replace(t, "EEUGUnloadTransport::FUN_00615cf5", FindUnloadTile);
    while (t.Case(10000)) {
        MakeUnits(t);
        sGoal.Clear();
        sGoal->mTransport = sThings[t.OneIn(5) ? 1 : 0];
        sGoal->mUnloadTile.SetXY(t.OneIn(5) ? kOffTheMap : 3, t.OneIn(5) ? kOffTheMap : 4);
        passengers[0] = sThings[t.Random(2, 4)];
        U32 *units = (U32 *)&sThings[0]->mUnknown6c;
        units[1] = (U32)passengers;
        units[2] = (U32)(passengers + t.Random(0, 2));
        sClasses[0]->mField_3a8 = t.Random(1, 6);
        (sGoal->*start)(sThings[0]);
        t.Put((EEUGUnloadTransport *)sGoal, sizeof(EEUGUnloadTransport));
    }
}

static Made<EETechTreeNode> sNodesOf[4];

static EETechTreeNode *__fastcall NodeOf(EETechTreeEpoch *epoch, int, S32 id)
{
    sRun->Put((U32)epoch);
    sRun->Put(id);
    return sRun->OneIn(4) ? NULL : (EETechTreeNode *)sNodesOf[id & 3];
}

static bool __fastcall CanResearch(EETechTreeNode *node, int)
{
    sRun->Put((U32)((char *)node - (char *)(EETechTreeNode *)sNodesOf[0]));
    return sRun->OneIn(2);
}

DIFFTEST(GarrisonUpgrade, "EEUGLoadGarrison::FUN_00614203")
{
    void (EEUGLoadGarrison::*find)();
    static Made<EEUGLoadGarrison> sGoal;
    static Made<TechData_005bd8cf> sData[4];
    static U32 sEffects[4];
    EEEvent *events;
    DbEffectRow *effects;
    EEUnitClass **classes;
    void *vftable = Original("EETechTreeNode::vftable");
    t.Function(find);
    t.Find("EEEvent::DAT_0093b1b8", events);
    t.Find("DAT_00919e70", effects);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    Replace(t, "EETechTreeEpoch::FUN_005bdfc1", NodeOf);
    Replace(0x005bef72, CanResearch);       // through the nodes' original table
    while (t.Case(20000)) {
        S32 i;
        MakeUnits(t);
        for (i = 0; i < 4; i++) {
            *(void **)(EETechTreeNode *)sNodesOf[i] = vftable;
            sNodesOf[i]->mData = sData[i];
            sData[i]->mEvent = i;
            sEffects[i] = t.Random(0, 9);
            events[i].mEffects = &sEffects[i];
            events[i].mEffectCount = 1;
        }
        for (i = 0; i < 10; i++)
            effects[i].newObject = t.OneIn(4) ? 9 : sClasses[t.Random(0, kThings - 1)]->mIndex;
        for (i = 0; i < kThings; i++) {
            classes[sClasses[i]->mIndex] = sClasses[i];
            sClasses[i]->mField_340 = t.Random(0, 14);
            sClasses[i]->mField_338 = t.Random(0, 9);
        }
        sGoal.Clear();
        sGoal->mIsValid = RandomBool(t);
        sGoal->mGarrisonCost = 77;
        sGoal->mGarrisonUpgrade = 79;
        sGoal->mContainer = sThings[0];
        (sGoal->*find)();
        t.Put((EEUGLoadGarrison *)sGoal, sizeof(EEUGLoadGarrison));
    }
}
