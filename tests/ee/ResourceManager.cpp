// The computer player's resource manager gives its idle citizens and boats work.
// What it asks to find something to gather is replaced on both sides, and says
// what it was asked.
#include "SmallWorld.h"

#include "../../src/ee/EECPBuildManager.h"
#include "../../src/ee/EECPCivilizationManager.h"
#include "../../src/ee/EECPResourceManager.h"
#include "../../src/ee/EECPUnitManager.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGBuildRepair.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/UnitClassRows.h"
#include "Watch.h"

typedef std::deque<EEComplexUnit *> Workers;

const S32 kWorkers = 24;
const S32 kPlaces = 5;              // what there is to gather from
const U32 kMostEach = 4;

static Made<EECPResourceManager> sManager;
static Made<EECPCivilizationManager> sCivilization;
static Made<EEComputerPlayer> sComputer;
static Made<EECPBuildManager> sBuild;
static Made<EECPUnitManager> sUnitManager;
static Made<EEComplexUnit> sWorkers[kWorkers];
static Made<EEUnitClass> sWorkerClasses[3];
static Made<EEUnit> sPlaces[kPlaces];
static Virtuals sClassFunctions;
static S32 sFound;                  // how often it still finds something
static S32 sRoom[kPlaces];          // for how many more there is room
static bool sIsTime;

static S32 WorkerNumber(void *unit) { return unit == NULL ? -1 : (S32)((Made<EEComplexUnit> *)unit - sWorkers); }
static S32 PlaceNumber(void *place) { return place == NULL ? -1 : (S32)((Made<EEUnit> *)place - sPlaces); }
static void Tell(S32 what, S32 first, S32 second)
{
    sTest->Put(what);
    sTest->Put(first);
    sTest->Put(second);
}
static EEUnit *FindPlace()
{
    return sFound-- > 0 ? (EEUnit *)sPlaces[sTest->Random(0, kPlaces - 1)] : NULL;
}
static void FindPlaces(U32 count, std::vector<EEUnit *> &places)
{
    places.clear();
    for (U32 i = sTest->Random(0, 3); i > 0 && places.size() < count; i--)
        places.push_back(sPlaces[sTest->Random(0, kPlaces - 1)]);
}

static void __fastcall Stops(EECPResourceManager *, void *, EEComplexUnit *unit) { Tell(1, WorkerNumber(unit), 0); }
static void __fastcall Starts(EECPResourceManager *, void *, EEComplexUnit *unit, U32 resource)
{
    Tell(2, WorkerNumber(unit), resource);
}
static void __fastcall OneBoatMore(EECPUnitManager *manager, void *, S32 count) { Tell(3, count, manager == sUnitManager); }
static EEUnit *__fastcall Food(EECPResourceManager *, void *, bool hasDropOff, bool isNear, EEUnit *citizen)
{
    Tell(4, hasDropOff * 2 + isNear, WorkerNumber(citizen));
    return FindPlace();
}
static U32 __fastcall Gatherers(EEWorld *, void *, EEUnit *place)
{
    Tell(5, PlaceNumber(place), 0);
    return sRoom[PlaceNumber(place)]-- > 0 ? kMostEach - 1 : kMostEach + sTest->Random(0, 1);
}
static void __fastcall Send(EECPResourceManager *, void *, EEComplexUnit *unit, EEUnit *place, EEComplexUnit *storage)
{
    Tell(6, WorkerNumber(unit), PlaceNumber(place));
    sTest->Put(storage == NULL);
}
static void __fastcall Farms(EECPResourceManager *, void *, U32 count, std::vector<EEUnit *> &farms)
{
    Tell(7, count, 0);
    FindPlaces(count, farms);
}
static void __fastcall NewFarms(EECPResourceManager *, void *, U32 count, std::vector<EEUnit *> &farms)
{
    Tell(8, count, 0);
    FindPlaces(count, farms);
}
static void __fastcall Animals(EECPResourceManager *, void *, U32 count, bool isNear, std::vector<EEUnit *> &animals)
{
    Tell(9, count, isNear);
    FindPlaces(count, animals);
}
static U16 __fastcall AreaOf(EEAIContinentManager *, void *, const U2DPoint<S32> &tile, S32 which)
{
    Tell(10, tile.GetX() * 100 + tile.GetY(), which);
    return (U16)(tile.GetX() / 7);
}
static bool __fastcall CanMake(EEPlayer *, void *, U32 unitClass, S32 count, UWideString *text)
{
    Tell(11, unitClass, count);
    sTest->Put(text == NULL);
    return !sTest->OneIn(4);
}
static void __fastcall TakeGoal(EEComplexUnit *unit, void *, EEUnitGoal *goal, bool isFirst, U32 unknown)
{
    EEUGBuildRepair *repair = dynamic_cast<EEUGBuildRepair *>(goal);

    Tell(12, WorkerNumber(unit), isFirst);
    sTest->Put(unknown);
    sTest->Put(repair != NULL);
    sTest->Put(goal->mUnknown1c);
}
static EEUGBuildRepair *__fastcall MakeRepair(EEUGBuildRepair *repair, void *, EEPlayer *player, EEUnit *target, bool isNow)
{
    Tell(13, player == sComputer, PlaceNumber(target));
    return new (repair) EEUGBuildRepair(isNow);
}
static void __fastcall SetState(EEComplexUnit *unit, void *, S32 state) { Tell(14, WorkerNumber(unit), state); }
static void __fastcall ClassTold(EEUnitClass *unitClass, void *, EEComplexUnit *unit)
{
    Tell(15, (S32)((Made<EEUnitClass> *)unitClass - sWorkerClasses), WorkerNumber(unit));
}
static EEComplexUnit *__fastcall DockOf(EECPResourceManager *, void *, EEUnit *boat)
{
    Tell(16, WorkerNumber(boat), 0);
    return sTest->OneIn(6) ? NULL : (EEComplexUnit *)sWorkers[sTest->Random(0, kWorkers - 1)];
}
static EEUnit *__fastcall FishOf(EECPResourceManager *, void *, EEUnit *dock)
{
    Tell(17, WorkerNumber(dock), 0);
    return sTest->OneIn(6) ? NULL : (EEUnit *)sPlaces[sTest->Random(0, kPlaces - 1)];
}
static EEUnit *__fastcall Tree(EECPResourceManager *, void *, S32 count, EEUnit *citizen)
{
    Tell(18, count, WorkerNumber(citizen));
    return FindPlace();
}
static EEUnit *__fastcall Mine(EECPResourceManager *, void *, U32 resource, EEUnit *citizen, bool isFarthest)
{
    Tell(19, resource * 2 + isFarthest, WorkerNumber(citizen));
    return FindPlace();
}
static void No() {}
static bool __fastcall IsTimeForIslands(EEComputerPlayer *) { return sIsTime; }
static U16 __fastcall ContinentAt(EEAIContinentManager *, void *, U32 x, U32 y)
{
    Tell(20, x, y);
    return (U16)(x % 3);
}
static U16 __fastcall ContinentOf(EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(21, WorkerNumber(unit), 0);
    return (U16)(WorkerNumber(unit) % 3);
}
static void __fastcall SendByShip(EECPResourceManager *, void *, std::vector<EEComplexUnit *> &citizens, EEUnit *place)
{
    Tell(22, citizens.size(), PlaceNumber(place));
    for (U32 i = 0; i < citizens.size(); i++)
        sTest->Put(WorkerNumber(citizens[i]));
}
static void PutWorkers(S32 what, Workers &workers)
{
    Tell(what, workers.size(), 0);
    for (Workers::iterator at = workers.begin(); at != workers.end(); ++at)
        sTest->Put(WorkerNumber(*at));
}
static void __fastcall IdleCitizens(EECPResourceManager *, void *, Workers &idle) { PutWorkers(23, idle); }
static void __fastcall IdleBoats(EECPResourceManager *, void *, Workers &idle) { PutWorkers(24, idle); }

static void ReplaceBoth(Test &t, U32 address, const char *name, void *by)
{
    Replace(address, by);
    Replace(t, name, by);
}

DIFFTEST(ResourceManagerWork, "EECPResourceManager::FUN_0048a554")
{
    static DbWorldRow sRows[23];
    void (EECPResourceManager::*work)();
    S32 i;
    S32 j;

    t.Function(work);
    sTest = &t;
    ReplaceBoth(t, 0x48b662, "EECPResourceManager::FUN_0048b662", (void *)Stops);
    ReplaceBoth(t, 0x48a4ec, "EECPResourceManager::FUN_0048a4ec", (void *)Starts);
    ReplaceBoth(t, 0x48fb05, "EECPUnitManager::FUN_0048fb05", (void *)OneBoatMore);
    ReplaceBoth(t, 0x48bba8, "EECPResourceManager::FUN_0048bba8", (void *)Food);
    ReplaceBoth(t, 0x52e5f7, "EEWorld::FUN_0052e5f7", (void *)Gatherers);
    ReplaceBoth(t, 0x48c81c, "EECPResourceManager::FUN_0048c81c", (void *)Send);
    ReplaceBoth(t, 0x48bfd0, "EECPResourceManager::FUN_0048bfd0", (void *)Farms);
    ReplaceBoth(t, 0x48bf4f, "EECPResourceManager::FUN_0048bf4f", (void *)NewFarms);
    ReplaceBoth(t, 0x48ba3b, "EECPResourceManager::FUN_0048ba3b", (void *)Animals);
    ReplaceBoth(t, 0x425f9f, "EEAIContinentManager::FUN_00425f9f", (void *)AreaOf);
    ReplaceBoth(t, 0x555710, "EEPlayer::FUN_00555710", (void *)CanMake);
    ReplaceBoth(t, 0x5f05bd, "EEComplexUnit::FUN_005f05bd", (void *)TakeGoal);
    Replace(t, "??0EEUGBuildRepair@@QAE@PAVEEPlayer@@PAVEEUnit@@_N@Z", (void *)MakeRepair);
    ReplaceBoth(t, 0x5efcf0, "EEComplexUnit::FUN_005efcf0", (void *)SetState);
    ReplaceBoth(t, 0x48c424, "EECPResourceManager::FUN_0048c424", (void *)DockOf);
    ReplaceBoth(t, 0x48bd93, "EECPResourceManager::FUN_0048bd93", (void *)FishOf);
    ReplaceBoth(t, 0x48c060, "EECPResourceManager::FUN_0048c060", (void *)Tree);
    ReplaceBoth(t, 0x48c204, "EECPResourceManager::FUN_0048c204", (void *)Mine);
    ReplaceBoth(t, 0x43123a, "EEComputerPlayer::FUN_0043123a", (void *)IsTimeForIslands);
    ReplaceBoth(t, 0x412f4c, "EEAIContinentManager::FUN_00412f4c", (void *)ContinentAt);
    ReplaceBoth(t, 0x41e111, "EEAIContinentManager::FUN_0041e111", (void *)ContinentOf);
    ReplaceBoth(t, 0x48a382, "EECPResourceManager::FUN_0048a382", (void *)SendByShip);
    ReplaceBoth(t, 0x48a1ae, "EECPResourceManager::FUN_0048a1ae", (void *)IdleCitizens);
    ReplaceBoth(t, 0x48a2b9, "EECPResourceManager::FUN_0048a2b9", (void *)IdleBoats);
    sClassFunctions.Fill((void *)No);
    sClassFunctions.Set(0x74 / 4, (void *)ClassTold);
    ((DbWorldRow **)&DAT_00917bb0.mRows)[1] = sRows;
    ((DbWorldRow **)&DAT_00917bb0.mRows)[2] = sRows + 23;
    sRows[22].field_10 = kMostEach;
    while (t.Case(4000)) {
        EECPResourceManager *manager = sManager;

        MakeWorld(t);
        EEWorld::DAT_00918300.mMap = t.OneIn(20) ? NULL : (EEMap *)sMap;
        sMap->mUnknown181730 = t.Random(0, 3);
        sIsTime = t.OneIn(3);
        sFound = t.OneIn(5) ? 0 : t.Random(0, 9);
        sManager.Clear();
        sComputer.Clear();
        sBuild.Clear();
        sCivilization.Clear();
        sCivilization->mPlayer = sComputer;
        sCivilization->mBuild = sBuild;
        sCivilization->mUnits = sUnitManager;
        sComputer->mUnknownefa = RandomBool(t);
        sBuild->mStart.SetXY(t.OneIn(4) ? kOffTheMap : t.Random(0, 9), t.Random(0, 9));
        manager->mCivilization = sCivilization;
        manager->mBoatTime = sPhysics->mTime + t.Random(-1, 1);
        for (i = 0; i < kPlaces; i++) {
            sPlaces[i].Clear();
            sPlaces[i]->mTileX = t.Random(0, 13);
            sPlaces[i]->mTileY = t.Random(0, 13);
            sRoom[i] = t.Random(0, 4);
        }
        for (i = 0; i < 3; i++) {
            sWorkerClasses[i].Clear();
            sClassFunctions.Give((EEUnitClass *)sWorkerClasses[i]);
            sWorkerClasses[i]->mClassType = i == 1 ? 22 : 6;
            sWorkerClasses[i]->mFamily = 17 + i / 2;
        }
        for (i = 0; i < kResourceCount; i++) {
            new (&manager->mGatherers[i]) Workers;
            manager->mWanted[i] = t.OneIn(3) ? 0 : t.Random(0, 12);
        }
        S32 boats = t.Random(0, 3);
        for (i = 0; i < kWorkers; i++) {
            EEComplexUnit *unit = sWorkers[i];

            sWorkers[i].Clear();
            unit->mClass = sWorkerClasses[t.Random(0, 3) < boats ? 1 : 0];
            unit->mHitPoints = t.OneIn(9) ? 0 : 5;
            unit->mResource = t.Random(0, 6);
            unit->mTileX = t.OneIn(12) ? kOffTheMap : t.Random(0, 13);
            unit->mTileY = t.OneIn(12) ? kOffTheMap : t.Random(0, 13);
            unit->mUnknown33b = t.OneIn(9);
            unit->mUnknown341 = t.OneIn(9);
            unit->mCurrentPhysicsAction = t.Random(0, 1);
            new (&unit->mCitizenBuildQueue) Workers;
            if (t.OneIn(9))
                unit->mCitizenBuildQueue.push_back(unit);
            if (t.OneIn(3)) {
                EEUGGather *gather = new EEUGGather(false);

                gather->mResourceTarget = t.OneIn(4) ? NULL : (EEUnit *)sPlaces[0];
                gather->mIsWaiting = !t.OneIn(3);
                unit->mUnknown1ec = gather;
            } else if (t.OneIn(5)) {
                EEUGAttackUnit *attack = new EEUGAttackUnit(false);

                attack->mTargetUnit = sPlaces[1];
                unit->mUnknown1ec = attack;
            }
            if (!t.OneIn(9))
                manager->mGatherers[t.OneIn(2) ? 0 : t.Random(0, kResourceCount - 1)].push_back(unit);
        }
        sPlaces[1]->mClass = sWorkerClasses[t.OneIn(2) ? 0 : 2];
        (manager->*work)();
        t.Put(manager->mBoatTime);
        for (i = 0; i < kResourceCount; i++) {
            PutWorkers(30 + i, manager->mGatherers[i]);
            manager->mGatherers[i].~Workers();
        }
        for (i = 0; i < kWorkers; i++) {
            EEUGGather *gather = dynamic_cast<EEUGGather *>(sWorkers[i]->mUnknown1ec);
            EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(sWorkers[i]->mUnknown1ec);

            if (gather != NULL)         // they'd let go of it
                gather->mResourceTarget = NULL;
            if (attack != NULL)
                attack->mTargetUnit = NULL;
            delete sWorkers[i]->mUnknown1ec;
            sWorkers[i]->mCitizenBuildQueue.~Workers();
        }
        EEWorld::DAT_00918300.mMap = sMap;
    }
    ((U32 *)&DAT_00917bb0.mRows)[1] = 0;
    ((U32 *)&DAT_00917bb0.mRows)[2] = 0;
}
