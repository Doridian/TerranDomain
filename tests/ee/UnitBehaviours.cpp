// The behaviours, EEUC*: what each kind of unit does, on a small map. What
// they call only notes that it was called.
#include "Ground.h"
#include "Watch.h"

#include "../../src/ee/DbFamily.h"
#include "../../src/ee/EEAirTrafficControl.h"
#include "../../src/ee/EEAIPathArea.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEPMAirAnimal.h"
#include "../../src/ee/EEPMAirplane.h"
#include "../../src/ee/EESoundObject.h"
#include "../../src/ee/EEUCAirAnimal.h"
#include "../../src/ee/EEUCAirplane.h"
#include "../../src/ee/EEUCBasicCitizen.h"
#include "../../src/ee/EEUCBasicPriest.h"
#include "../../src/ee/EEUCBuilding.h"
#include "../../src/ee/EEUCGate.h"
#include "../../src/ee/EEUCLandTransport.h"
#include "../../src/ee/EEUCNavalBuilding.h"
#include "../../src/ee/EEUCNavalTransport.h"
#include "../../src/ee/EEUCSeaAnimal.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGExplore.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEUnitSet.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/ModelPoints.h"
#include "../../src/ee/UnitAIWords.h"
#include "../../src/ee/UnitFunctions.h"

static Virtuals sClassVirtuals;
static Virtuals sPlayerVirtuals;

static bool __fastcall SometimesTrue(void *) { return sTest->OneIn(2); }
static bool __fastcall MostlyTrue(void *) { return !sTest->OneIn(5); }

// some of the things on the tiles
static void PutOnTiles(Test &t)
{
    for (S32 i = 0; i < kThings; i++) {
        RTSTile *tile = sTiles[t.Random(0, 3)];
        sNodes[i].mUnit = t.OneIn(8) ? NULL : (EEComplexUnit *)sThings[i];
        sNodes[i].mNext = tile->mFirstUnit;
        tile->mFirstUnit = &sNodes[i];
    }
}

// ---- the ground ----

static void Corner(Test &t)
{
    float (RTSMap::*corner)(U32, U32);      // EEMap has two bases, and so other pointers to members
    t.Function(corner);
    while (t.Case(5000)) {
        MakeWorld(t);
        MakeGround(t);
        t.Put((((RTSMap *)(EEMap *)sMap)->*corner)(t.Random(-1, kSize), t.Random(-1, kSize)));
    }
}

DIFFTEST(HighestCorner, "EEMap::FUN_006040f1") { Corner(t); }
DIFFTEST(LowestCorner, "EEMap::FUN_0060427f") { Corner(t); }

// ---- gates ----

DIFFTEST(GateDirection, "FUN_00603069")
{
    void (*look)(const U2DPoint<S32> &, U32 &);
    t.Function(look);
    while (t.Case(20000)) {
        MakeWorld(t);
        PutOnTiles(t);
        for (S32 i = 0; i < kThings; i++) {
            sThings[i]->mClass->mIsInSet9 = !t.OneIn(4);
            sThings[i]->mLink = t.OneIn(4) ? NULL : (RTSUnitLink *)sNodes;
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown33d = !t.OneIn(4);
            sThings[i]->mUnknown270 = i;
        }
        U32 direction = 99;
        look(U2DPoint<S32>(t.OneIn(10) ? kSize : t.Random(0, 3), t.OneIn(10) ? -1 : 0), direction);
        t.Put(direction);
    }
}

// ---- missiles ----

DIFFTEST(MissileIsOverTarget, "FUN_00605d3c")
{
    bool (*isOver)(EEComplexUnit *, EEUnit *);
    t.Function(isOver);
    while (t.Case(20000)) {
        MakeWorld(t);
        S32 parts = t.Random(1, 4);
        for (S32 i = 1; i <= parts; i++) {
            sThings[i]->mUnknown1cc = i > 1 ? (EEComplexUnit *)sThings[i - 1] : NULL;
            sThings[i]->mUnknown1d0 = i < parts ? (EEComplexUnit *)sThings[i + 1] : NULL;
            sThings[i]->mTileX = t.Random(-1, 5);
            sThings[i]->mTileY = t.Random(-1, 5);
            sThings[i]->mTile = sTiles[t.Random(0, 9)];
        }
        sThings[0]->mTile = sTiles[t.Random(0, 6) * kSize + t.Random(0, 6)];
        if (t.OneIn(4))
            sThings[0]->mTile = sTiles[t.Random(0, 9)];
        t.Put(isOver(sThings[0], sThings[t.Random(1, parts)]));
    }
}

// ---- transports ----

DIFFTEST(TransportNearest, "EEUCTransport::FUN_00608d6b")
{
    S32 (EEUCTransport::*find)(std::vector<EEUnit *> *, U2DPoint<S32>, U2DPoint<S32> *);
    static Made<EEUCTransport> sTransport;
    t.Function(find);
    while (t.Case(20000)) {
        MakeWorld(t);
        std::vector<EEUnit *> units;
        for (S32 i = t.Random(0, kThings); i > 0; i--) {
            sThings[i - 1]->mTileX = t.Random(0, 100);
            sThings[i - 1]->mTileY = t.Random(0, 100);
            units.push_back(sThings[i - 1]);
        }
        U2DPoint<S32> place(-7, -8);
        t.Put((sTransport->*find)(&units, U2DPoint<S32>(t.Random(0, 100), t.Random(0, 100)), &place));
        t.Put(place.GetX());
        t.Put(place.GetY());
    }
}

static U16 __fastcall AreaOf(void *, void *, U32 x, U32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return (U16)sTest->Random(1, 2);
}
static bool __fastcall NoteLoad(void *, void *, EEUnit *container, EEUnit *unit)
{
    PutThing(*sTest, container);
    PutThing(*sTest, unit);
    return !sTest->OneIn(3);
}
static bool __fastcall NoteUnload(void *, void *, EEUnit *container, U32 x, U32 y)
{
    PutThing(*sTest, container);
    sTest->Put(x);
    sTest->Put(y);
    return !sTest->OneIn(3);
}

static void MakePlaces(Test &t)
{
    MakeWorld(t);
    for (S32 i = 0; i < 2; i++) {
        sThings[i]->mTileX = t.OneIn(8) ? kOffTheMap : t.Random(0, 100);
        sThings[i]->mTileY = t.Random(0, 100);
    }
}

DIFFTEST(LandTransportLoads, "EEUCLandTransport::FUN_00609095")
{
    bool (EEUCLandTransport::*can)(EEUnit *, EEUnit *);
    static Made<EEUCLandTransport> sTransport;
    t.Function(can);
    sTest = &t;
    Replace(t, "EEAIContinentManager::FUN_00412f4c", AreaOf);
    Replace(t, "EEUCTransport::FUN_00609095", NoteLoad);
    while (t.Case(5000)) {
        MakePlaces(t);
        t.Put((sTransport->*can)(sThings[0], sThings[1]));
    }
}

DIFFTEST(LandTransportUnloads, "EEUCLandTransport::FUN_0060a15b")
{
    bool (EEUCLandTransport::*can)(EEUnit *, U32, U32);
    static Made<EEUCLandTransport> sTransport;
    t.Function(can);
    sTest = &t;
    Replace(t, "EEAIContinentManager::FUN_00412f4c", AreaOf);
    Replace(t, "EEUCTransport::FUN_0060a15b", NoteUnload);
    while (t.Case(5000)) {
        MakePlaces(t);
        t.Put((sTransport->*can)(sThings[0], t.Random(0, 100), t.Random(0, 100)));
    }
}

// ---- animals of the sea ----

DIFFTEST(SeaAnimalSwims, "EEUCSeaAnimal::FUN_006070b8")
{
    void (EEUCSeaAnimal::*swim)(EEUnit *, std::vector<GE3DPoint> *, bool);
    static Made<EEUCSeaAnimal> sAnimal;
    t.Function(swim);
    while (t.Case(20000)) {
        MakeWorld(t);
        MakeGround(t);
        for (S32 y = 0; y <= kSize; y++) {
            for (S32 x = 0; x <= kSize; x++)
                sPoints[y][x].mZ = t.RandomFloat(-6.0f, -0.5f);
        }
        sPhysics->mRandom = URandom(t.Random());
        sAnimal->mIndex = t.OneIn(2) ? 661 : 7;
        GETransformation location;
        location.SetPosition(1.0f, 1.0f, t.RandomFloat(-3.0f, 0.0f));
        memcpy((void *)&sThings[0]->mModel.GetLocation(), &location, sizeof(location));
        std::vector<GE3DPoint> path;
        for (S32 i = t.Random(0, 6); i > 0; i--)
            path.push_back(GE3DPoint(t.RandomFloat(0.0f, 8.5f), t.RandomFloat(0.0f, 8.5f), 0.0f));
        (sAnimal->*swim)(sThings[0], &path, t.OneIn(2));
        for (U32 j = 0; j < path.size(); j++)
            t.Put(&path[j], sizeof(GE3DPoint));
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

// ---- priests ----

static Made<EEUCBasicPriest> sPriest;
static DbWorldRow sRows[60];

static void MakeWorldTable(Test &t)
{
    EEWorldTable *table;
    t.Find("DAT_00917bb0", table);
    table->mRows.clear();
    for (S32 i = 0; i < 60; i++)
        table->mRows.push_back(sRows[i]);
}

DIFFTEST(PriestPower, "EEUCBasicPriest::FUN_005ffeea")
{
    S32 (EEUCBasicPriest::*power)(EEComplexUnit *);
    t.Function(power);
    while (t.Case(5000)) {
        MakeWorld(t);
        sRows[46].field_10 = t.Random(-3, 20);
        MakeWorldTable(t);
        sThings[0]->mUpgrade->mPower = t.Random(-3, 20);
        t.Put((sPriest->*power)(sThings[0]));
    }
}

static bool __fastcall HasEffect(EEComplexUnit *, void *, S32 kind) { sTest->Put(kind); return sTest->OneIn(3); }

DIFFTEST(PriestConverts, "EEUCBasicPriest::FUN_00600381")
{
    bool (EEUCBasicPriest::*can)(EEComplexUnit *, EEUnit *, bool *);
    static float sHits[2][2];
    static float *sFamilies[2] = { sHits[0], sHits[1] };
    float ***families;
    t.Function(can);
    sTest = &t;
    t.Find("DAT_008d200c", families);
    *families = sFamilies;
    sClassVirtuals.Fill(MostlyTrue);
    Replace(t, "EEComplexUnit::FUN_005ec271", HasEffect);
    while (t.Case(40000)) {
        MakeWorld(t);
        sRows[46].field_10 = t.Random(1, 4);
        MakeWorldTable(t);
        for (S32 i = 0; i < 4; i++)
            sHits[i / 2][i % 2] = t.OneIn(4) ? 0.0f : 1.0f;
        EEComplexUnit *unit = sThings[0];
        EEComplexUnit *target = sThings[1];
        sClassVirtuals.Give(target->mClass);
        sPriest->mClassType = t.Random(0, 1);
        sPriest->mAmmoType = t.Random(0, 1);
        unit->mPower = t.Random(0, 5);
        unit->mUpgrade->mPower = t.Random(1, 4);
        unit->mUpgrade->mConversionPercent = t.OneIn(5) ? 0.0f : 0.5f;
        unit->mUpgrade->mConvertPriest = t.OneIn(2);
        unit->mUpgrade->mConvertBuilding = t.OneIn(2);
        unit->mClass->mIsInSet38 = t.OneIn(4);
        unit->mPlayer = sPlayers[0];
        target->mPlayer = sPlayers[t.OneIn(8) ? 0 : 1];
        sPlayers[0]->mIsEnemy[1] = !t.OneIn(5);
        target->mClass->mClassType = t.Random(0, 1);
        target->mClass->mFamily = t.Random(0, 1);
        target->mClass->mIsInSet38 = t.OneIn(4);
        target->mUpgrade->mField_240 = t.OneIn(6) ? 1.0f : 0.5f;
        target->mUnknown33b = t.OneIn(8);
        target->mHitPoints = t.Random(0, 6);
        bool isProtected = false;
        t.Put((sPriest->*can)(unit, target, &isProtected));
        t.Put(isProtected);
    }
}

// ---- citizens ----

static void __fastcall NoteState(EEUnitClass *, void *, EEComplexUnit *unit)
{
    sTest->Put("state");
    PutThing(*sTest, unit);
}
static void __fastcall NoteGoal(EEUnitGoal *, void *, EEComplexUnit *unit)
{
    sTest->Put("goal");
    PutThing(*sTest, unit);
}
static EEComplexUnit *__fastcall FindStorage(EEUnitClass *, void *, EEComplexUnit *, bool withoutLast)
{
    sTest->Put(withoutLast);
    return sTest->OneIn(3) ? NULL : (EEComplexUnit *)sThings[2];
}
static void *__fastcall MakeGather(void *goal, void *, EEUnit *resource, EEUnit *storage, bool isForced)
{
    PutThing(*sTest, resource);
    PutThing(*sTest, storage);
    sTest->Put(isForced);
    return goal;
}
static void __fastcall NoteOrder(EEComplexUnit *, void *, EEUnitGoal *, bool now, U32 queue)
{
    sTest->Put(now);
    sTest->Put(queue);
}

DIFFTEST(CitizenState, "EEUCBasicCitizen::FUN_0061ad41")
{
    void (EEUCBasicCitizen::*enter)(EEComplexUnit *);
    static Made<EEUCBasicCitizen> sCitizen;
    static Made<EEUnitGoal> sGoal;
    static Made<EEUnitAction> sAction;
    static Virtuals sGoalVirtuals;
    static const S32 sStates[] = { kStateFindNewStorage, kStateFindStorage, kStateTaskSmartCitizen, kStateDying,
        kStateResourcesRotting, kStateIdle, kStateRepairBuilding, kStateGatherResource, kStateAddResourceToStorage,
        kStateFindNewResource, kStateWaitForBuildSiteToClear, kStateConvertToLocationGoal, kStateMoveToWaitingArea,
        kStateNotifyWaitingCitizen, kStateCheckForOpenPosition, kStateWaitForOpenPosition, kStateFindFarm,
        kStateMoveToResource, kStateMoveToStorage, kStateMoveToRepairSite };
    const S32 kStates = sizeof(sStates) / sizeof(sStates[0]);
    t.Function(enter);
    sTest = &t;
    sGoalVirtuals.Fill(NoteGoal);
    sPlayerVirtuals.Fill(SometimesTrue);
    Replace(t, "EEUnitClass::FUN_0061ad41", NoteState);
    Replace(t, "EEUCBasicCitizen::FUN_005ff597", FindStorage);
    Replace(t, "??0EEUGGather@@QAE@PAVEEUnit@@PAVEEComplexUnit@@_N@Z", MakeGather);
    Replace(t, "EEComplexUnit::FUN_005f05bd", NoteOrder);
    while (t.Case(40000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        for (S32 i = 0; i < 3; i++)
            sPlayerVirtuals.Give((EEPlayer *)sPlayers[i]);
        sGoalVirtuals.Give((EEUnitGoal *)sGoal);
        unit->mCurrentGoal = t.OneIn(2) ? NULL : (EEUnitGoal *)sGoal;
        // near a state's number, too
        sAction->mState = sStates[t.Random(0, kStates - 1)] + (t.OneIn(4) ? t.Random(-1, 1) : 0);
        unit->mAction = t.OneIn(20) ? NULL : (EEUnitAction *)sAction;
        unit->mUnknown27c = 5;
        t.Put(unit->GetState());
        t.Put(unit->mCurrentGoal != NULL);
        (sCitizen->*enter)(unit);
        t.Put(unit->mResourceAmount);
        t.Put(unit->mUnknown27c);
    }
}

// ---- what flies ----

static Made<EEUnitAction> sAction;
static Made<EEUGAttackUnit> sGoal;
static Made<EEUGAttackUnit> sGoalBefore;
static Virtuals sGoalVirtuals;
static Virtuals sUnitVirtuals;

// the unit is in one of the states, or in one with a number beside theirs
static void EnterOneOf(Test &t, EEComplexUnit *unit, const S32 *states, S32 count)
{
    sAction->mState = states[t.Random(0, count - 1)] + (t.OneIn(6) ? t.Random(-1, 1) : 0);
    unit->mAction = sAction;
    t.Put(unit->GetState());
}

static void Stand(Test &t, EEComplexUnit *unit)
{
    GETransformation location;
    location.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(-1.0f, 4.0f));
    memcpy((void *)&unit->mModel.GetLocation(), &location, sizeof(location));
    unit->mTileX = t.OneIn(8) ? kOffTheMap : t.Random(0, 8);
    unit->mTileY = t.Random(0, 8);
}

static void WatchUnit(Test &t)
{
    sTest = &t;
    Watch(t, "EEComplexUnit::FUN_005eae25", "i:v");
    Watch(t, "EEComplexUnit::FUN_005e8715", "ub:r");
    Watch(t, "EEComplexUnit::FUN_005edcf4", ":r");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "i:v");
    Watch(t, "EEComplexUnit::FUN_005e9770", ":v");
    Watch(t, "EEComplexUnit::FUN_005ec69d", "L:r");
    Watch(t, "EEComplexUnit::FUN_005efd6d", "iib:v");
    Watch(t, "EEComplexUnit::FUN_005f05bd", "pbi:v");
    Watch(t, "EEUnitClass::FUN_0061ad41", "u:v");
}

static void __fastcall SetAirport(EEComplexUnit *unit, void *, EEComplexUnit *airport)
{
    sTest->Put("SetAirport");
    PutThing(*sTest, airport);
    unit->mUnknown1d4 = airport;
}

template <class T>
static void EntersState(Test &t, const char *table, const char *model)
{
    static const S32 sStates[] = { kStateBrake, kStateTaxi, kStateClimb, kStateFly, kStateDescend, kStateCircle,
        kStateBoardTransport, kStateCircleAirtrafficController, kStateContinueToTaxi, kStateContinueToClimb,
        kStateContinueToFly, kStateContinueToDescend, kStateContinueToBrake, kStateContinueToWaitForLandingClearance,
        kStateEmergencyTakeoff, kStateHoldingPattern, kStateHoldingPattern, kStateLand, kStateRecalculateLanding,
        kStateSearchForSecondaryTarget, kStateSearchForSecondaryTarget, kStateTakeoff, kStateTakeoff, kStateTakeoff,
        kStateRequestLanding, kStateWaitForLandingClearance, kStateAttackEnemyUnit, kStateFaceEnemyUnit,
        kStateRunFromAttacker, kStateInitialAttackState, kStateCheckRange, kStateShouldIFollowEnemyUnit,
        kStatePrepareToMove, kStatePrepareToMove, kStatePrepareToMove, kStateDying, kStateDying, kStateResourcesRotting,
        kStateIdle };
    static const unsigned char sKinds[] = { kGoalAttackUnit, kGoalAttackUnit, kGoalExplore, kGoalAttackGround };
    static Made<T> sClass;
    static Made<EEPMAirplane> sModel;
    static Virtuals sModelVirtuals;
    static Virtuals sOtherGoal;
    static Made<EEAirTrafficControl> sControl;
    static Made<EESoundObject> sSound;
    static Made<EEUnitBehavior> sBehavior;
    static Made<EEUnitClass> sBomb;
    void (T::*enter)(EEComplexUnit *);
    t.Function(enter);
    WatchUnit(t);
    sClassVirtuals.Copy(table, 60);
    sClassVirtuals.Set(9, Watch("height", "ul:f"));
    sClassVirtuals.Set(11, Watch("sound", "upFFF:v"));
    sClassVirtuals.Set(29, Watch("enter", "u:v"));
    sUnitVirtuals.Copy("EEComplexUnit::vftable", 60);
    sUnitVirtuals.Set(24, Watch("remove", "bbb:v"));
    sGoalVirtuals.Copy("EEUGAttackUnit::vftable", 40);
    sOtherGoal.Copy("EEUGLocation::vftable", 40);
    sGoalVirtuals.Set(2, Watch("place", "uL:v"));
    sOtherGoal.Set(2, Watch("place", "uL:v"));
    sModelVirtuals.Copy(model, 40);
    sMade[12] = (U32)Watch("state", ":r");
    Replace(t, "EEComplexUnit::FUN_005f0755", SetAirport);
    Watch(t, "??0EEUGLocation@@QAE@MMM_N00M0E@Z", "fffbbbfbb:h");
    Watch(t, "EEUGAttackUnit::FUN_0060b544", "u:v");
    Watch(t, "EEUnitClass::FUN_00621277", "ullb:v");
    Watch(t, "EEUCAirplane::FUN_005fa38d", "u:b");
    Watch(t, "EEUCAirplane::FUN_005fcaa8", "ub:v");
    Watch(t, "EEUCAirplane::FUN_005fcec6", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fd3d6", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fd69d", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fd966", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fdc2e", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fdef6", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fdfb4", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fe072", "u:v");
    Watch(t, "EEUCAirplane::FUN_005fe130", "u:v");
    Watch(t, "RTSPhysics::FUN_004446a5", ":f");
    Watch(t, "EEAirTrafficControl::FUN_00543b07", "uu:v");
    Watch(t, "EEAirTrafficControl::FUN_00543f92", "u:u");
    Watch(t, "EEAirTrafficControl::FUN_005428fb", "uui:r");
    Watch(t, "FUN_0062ebee", "_uiif:u");
    Watch(t, "FUN_00633413", "_uULp:v");
    Watch(t, "FUN_00633541", "_uuff:f");
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?Play@SESoundManager@@QAEKKMMM_NPAD@Z"),
            Watch("play", "ifffbp:r"));
    while (t.Case(100000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sControl.Clear();
        for (S32 a = t.Random(0, 3); a > 0; a--) {
            EEAirport airport;
            memset(&airport, 0, sizeof(airport));
            airport.mAirport = sThings[t.Random(1, 5)];
            sControl->mAirports.push_back(airport);
        }
        sUnitVirtuals.Give((EEUnit *)unit);
        sModelVirtuals.Give((EEPhysicsModel *)(EEPMAirplane *)sModel);
        sClassVirtuals.Give((EEUnitClass *)sClass);
        (t.OneIn(5) ? sOtherGoal : sGoalVirtuals).Give((EEUnitGoal *)sGoal);
        sClass->mPhysicsModel = (EEPMAirplane *)sModel;
        sClass->mField_1d4 = t.RandomFloat(1.0f, 5.0f);
        sClass->mAmmunition = t.Random(1, 9);
        sClass->mField_dc = t.OneIn(4) ? NULL : (EEUnitClass *)sBomb;
        sBomb->mClassType = t.OneIn(4) ? 1 : kClassBomb;
        sPhysics->mRandom = URandom(t.Random());
        for (S32 i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            Stand(t, thing);
            thing->mComplexUnit = t.OneIn(5) ? NULL : thing;
            thing->mVelocity = t.OneIn(2) ? 0.0f : 1.0f;
            thing->mUnknown26c = t.Random(0, 3);
            ((EEPlayer *)thing->mPlayer)->mAirTrafficControls[0] = sControl;
            ((EEPlayer *)thing->mPlayer)->mAirTrafficControls[1] = sControl;
        }
        EnterOneOf(t, unit, sStates, sizeof(sStates) / sizeof(sStates[0]));
        unit->mClass->mField_344 = t.Random(1, 2);
        unit->mBehavior = sBehavior;
        sBehavior->mField_6e = t.OneIn(2);
        unit->mUnknown1d4 = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(1, 5)];
        unit->mUnknown1d8 = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(1, 5)];
        for (S32 w = t.Random(0, 6); w > 0; w--)
            unit->mWaypoints.push_back(EEWaypoint());
        sGoal->mKind = sKinds[t.Random(0, 3)];
        sGoal->mUnknown1c = t.OneIn(2);
        sGoal->mTargetUnit = t.OneIn(6) ? NULL : (EEUnit *)sThings[t.Random(1, 5)];
        S32 state = unit->GetState();
        if ((state == kStateLand || state == kStateRecalculateLanding) && unit->mUnknown1d4 == NULL)
            unit->mUnknown1d4 = sThings[1];         // it reads that without a look
        unit->mCurrentGoal = state != kStatePrepareToMove && t.OneIn(4) ? NULL : (EEUnitGoal *)sGoal;
        unit->mClearanceGranted = t.OneIn(2);
        unit->mUnknown335 = t.OneIn(2);
        unit->mUnknown33f = t.OneIn(2);
        unit->mFlightTime = t.Random(0, 1);
        unit->mUnknown214 = t.OneIn(2) ? -10000.0f : t.RandomFloat(-1.0f, 1.0f);
        unit->mCruiseAltitude = t.RandomFloat(0.0f, 6.0f);
        unit->mAngularVelocity.Set(t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f), t.RandomFloat(-1.0f, 1.0f));
        unit->mUpgrade->mRange = t.RandomFloat(0.1f, 1.2f);
        unit->mUpgrade->mFlightTime = t.Random(0, 1000);
        unit->mUpgrade->mField_164 = t.OneIn(2) ? NULL : (EESoundObject *)sSound;
        (sClass->*enter)(unit);
        PutUnit(t, unit);
    }
}

DIFFTEST(AirAnimalState, "EEUCAirAnimal::FUN_0061ad41")
{
    EntersState<EEUCAirAnimal>(t, "EEUCAirAnimal::vftable", "EEPMAirAnimal::vftable");
}
DIFFTEST(AirplaneState, "EEUCAirplane::FUN_0061ad41")
{
    EntersState<EEUCAirplane>(t, "EEUCAirplane::vftable", "EEPMAirplane::vftable");
}

// ---- each tick ----

static Made<EEGoalQueueContainer> sQueues[4];

// empty queues for its orders
static void GiveQueues(EEComplexUnit *unit, S32 count)
{
    for (S32 i = 0; i < 4; i++)
        sQueues[i].Clear();
    ((U32 *)&unit->mGoalQueues)[1] = (U32)(EEGoalQueueContainer *)sQueues[0];
    ((U32 *)&unit->mGoalQueues)[2] = (U32)((EEGoalQueueContainer *)sQueues[0] + count);
}

template <class T>
static void Ticks(Test &t, const char *table)
{
    static const S32 sStates[] = { kStateIdle, kStateCircle, kStateWaitForLandingClearance, kStateCircleAirtrafficController,
        kStateFaceEnemyUnit, kStateAttackEnemyUnit, kStateAttackLocation, kStateWaitForReload, kStateUnitRotting,
        kStateConvertEnemyUnit, kStateResourcesRotting, kStateFly, kStateFly };
    static const unsigned char sKinds[] = { kGoalHealUnit, kGoalAttackUnit };
    static Made<T> sClass;
    static Made<EEPhysicsModel> sModel;
    void (T::*tick)(EEComplexUnit *);
    t.Function(tick);
    sTest = &t;
    sClassVirtuals.Copy(table, 60);
    sClassVirtuals.Set(46, Watch("smokes", "u:v"));
    sClassVirtuals.Set(47, Watch("frame", "u:r"));
    sGoalVirtuals.Fill(Watch("goal's tick", "u:v"));
    Watch(t, "EEUCAirplane::FUN_005fd12f", "u:r");
    Watch(t, "EEUCBasicPriest::FUN_005fff1b", "u:v");
    Watch(t, "EEGoalQueueContainer::FUN_005f5aa2", ":v");
    Watch(t, "EEComplexUnit::FUN_005efc7c", ":n");
    Watch(t, "EEComplexUnit::FUN_005efc8e", ":v");
    Watch(t, "EEComplexUnit::FUN_005fe930", ":v");
    Watch(t, "EEComplexUnit::FUN_005fe95c", ":v");
    Watch(t, "EEComplexUnit::FUN_005fe985", ":v");
    Watch(t, "EEComplexUnit::FUN_005e9641", ":v");
    Watch(t, "EEComplexUnit::FUN_0060086a", ":v");
    Watch(t, "EEComplexUnit::FUN_00600822", ":v");
    Watch(t, "EEPhysicsModel::FUN_00549f82", "u:v");
    Watch(t, "EEUnitClass::FUN_00625842", "u:v");
    Watch(t, "EEUnitClass::FUN_00625904", "u:v");
    Watch(t, "EEUnitClass::FUN_0062405b", "uii:v");
    Watch(t, "EEUnitClass::FUN_00625b47", "u:v");
    Watch(t, "EEUnitClass::FUN_006048ab", "u:v");
    while (t.Case(50000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sClassVirtuals.Give((EEUnitClass *)sClass);
        sGoalVirtuals.Give((EEUnitGoal *)sGoal);
        sGoal->mKind = sKinds[t.Random(0, 1)];
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(5);
        sPhysics->mTickMilliseconds = t.Random(0, 1500);
        sClass->mPhysicsModel = t.OneIn(5) ? NULL : (EEPhysicsModel *)sModel;
        sClass->mIsInSet81 = t.OneIn(2);
        sClass->mField_1e4 = t.Random(0, 1);
        sClass->mField_38c = t.Random(0, 2);
        EnterOneOf(t, unit, sStates, sizeof(sStates) / sizeof(sStates[0]));
        if (t.OneIn(20))
            unit->mAction = NULL;
        unit->mCurrentGoal = t.OneIn(4) ? NULL : (EEUnitGoal *)sGoal;
        unit->mTileX = t.OneIn(5) ? kOffTheMap : 3;
        unit->mModel.mFrame = t.Random(0, 9);
        unit->mFlightTime = t.Random(-100, 4000);
        unit->mCurrentPhysicsOrder = t.OneIn(2) ? 5 : t.Random(0, 3);
        unit->mRottingAwayTime = t.Random(-100, 2000);
        unit->mUnknown2cc = t.Random(-100, 2000);
        unit->mUnknown300 = 9;
        unit->mPower = t.Random(0, 6);
        unit->mUpgrade->mField_38c = t.Random(0, 3);
        unit->mUpgrade->mPower = t.Random(0, 9);
        GiveQueues(unit, t.Random(0, 3));
        for (S32 i = 0; i < 3; i++) {
            sQueues[i]->mUnknown24 = t.OneIn(2);
            if (t.OneIn(2))
                sQueues[i]->mGoals.push_back((EEUnitGoal *)sGoal);
        }
        (sClass->*tick)(unit);
        PutUnit(t, unit);
        EEWorld::DAT_00918300.mUnknownba0 = false;
    }
}

DIFFTEST(AirplaneTick, "EEUCAirplane::FUN_00604e69") { Ticks<EEUCAirplane>(t, "EEUCAirplane::vftable"); }
DIFFTEST(PriestTick, "EEUCBasicPriest::FUN_00604e69") { Ticks<EEUCBasicPriest>(t, "EEUCBasicPriest::vftable"); }

// ---- the triggers of a priest ----

DIFFTEST(PriestTriggers, "EEUCBasicPriest::FUN_0061b677")
{
    static const U32 sTriggers[] = { kTriggerEnemyUnitConverted, kTriggerGoalIsConversion, kTriggerConvertGoalStillValid,
        kTriggerHasEnoughManaForConversion, kTriggerAttackerIsLegalConversionTarget };
    static Virtuals sOtherGoal;
    S32 (EEUCBasicPriest::*isTrue)(EEComplexUnit *, U32);
    t.Function(isTrue);
    sTest = &t;
    sClassVirtuals.Copy("EEUCBasicPriest::vftable", 60);
    for (S32 i = 40; i < 60; i++)
        sClassVirtuals.Set(i, Watch("can convert", "uup:b"));
    sGoalVirtuals.Copy("EEUGAttackUnit::vftable", 40);
    sOtherGoal.Copy("EEUGLocation::vftable", 40);
    Watch(t, "EEUCBasicPriest::FUN_005ffeea", "u:r");
    Watch(t, "EEUCBasicPriest::FUN_00600381", "uup:b");
    Watch(t, "EEUnitClass::FUN_0061b677", "ui:r");
    while (t.Case(40000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sClassVirtuals.Give((EEUnitClass *)sPriest);
        (t.OneIn(5) ? sOtherGoal : sGoalVirtuals).Give((EEUnitGoal *)sGoal);
        U32 trigger = sTriggers[t.Random(0, 4)] + (t.OneIn(6) ? t.Random(-1, 1) : 0);
        for (S32 j = 0; j < kThings; j++) {
            sThings[j]->mComplexUnit = sThings[j];
            sThings[j]->mLink = t.OneIn(2) ? NULL : (RTSUnitLink *)sNodes;
            sThings[j]->mUnknown33b = t.OneIn(2);
        }
        // the trigger for what's converted needs a target
        sGoal->mTargetUnit = trigger != kTriggerEnemyUnitConverted && t.OneIn(4) ? NULL : (EEUnit *)sThings[t.Random(1, 5)];
        unit->mCurrentGoal = t.OneIn(5) ? NULL : (EEUnitGoal *)sGoal;
        unit->mUnknown1dc = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[2];
        unit->mPower = t.Random(0, 4);
        t.Put((sPriest->*isTrue)(unit, trigger));
    }
}

// ---- what a priest converts ----

static S32 SomeUnits(const GE3DPoint &location, float distance, std::vector<EEComplexUnit *> &units)
{
    sTest->Put(&location, sizeof(location));
    sTest->Put(distance);
    for (S32 i = sTest->Random(0, 4); i > 0; i--)
        units.push_back(sThings[sTest->Random(0, kThings - 1)]);
    return units.size();
}

static void WatchSounds()
{
    Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?Play@SESoundManager@@QAEKKMMM_NPAD@Z"),
            Watch("play", "ifffbp:r"));
}

DIFFTEST(PriestHasConverted, "EEUCBasicPriest::FUN_006000c6")
{
    static Made<EESoundObject> sSound;
    void (EEUCBasicPriest::*convert)(EEComplexUnit *, EEUnit *);
    t.Function(convert);
    sTest = &t;
    sClassVirtuals.Fill(Watch("can convert", "uuB:b"));
    Watch(t, "EEComplexUnit::FUN_005e9641", ":v");
    Watch(t, "EEUCBasicPriest::FUN_005ffeea", "u:r");
    Watch(t, "EEUCBasicPriest::FUN_00600381", "uuB:b");
    Watch(t, "FUN_00638670", "_uib:w");
    Replace(t, "FUN_00635f39", (void *)SomeUnits);
    WatchSounds();
    while (t.Case(20000)) {
        MakeWorld(t);
        sRows[35].field_0 = t.RandomFloat(1.0f, 5.0f);
        MakeWorldTable(t);
        sClassVirtuals.Give((EEUnitClass *)sPriest);
        for (S32 i = 0; i < kThings; i++) {
            Stand(t, sThings[i]);
            sThings[i]->mUpgrade->mField_150 = t.OneIn(3) ? NULL : (EESoundObject *)sSound;
        }
        sThings[0]->GetPlayer()->mUnknownb3d = t.OneIn(2);
        sThings[0]->mPower = t.Random(0, 9);
        sThings[0]->mUnknown300 = t.Random(0, 1);
        (sPriest->*convert)(sThings[0], sThings[1]);
        PutUnit(t, sThings[0]);
    }
}

// ---- where a citizen goes ----

static bool Granaries(EEComplexUnit *granary, std::vector<EEComplexUnit *> &granaries)
{
    PutThing(*sTest, granary);
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        granaries.push_back(sThings[sTest->Random(1, kThings - 1)]);
    return true;
}

DIFFTEST(CitizenStorage, "EEUCBasicCitizen::FUN_005ff597")
{
    static Made<EEUGGather> sGather;
    static Made<EEUCBasicCitizen> sCitizen;
    static const S32 sIndices[] = { 36, 65, 42, 7, 52 };
    EEComplexUnit *(EEUCBasicCitizen::*find)(EEComplexUnit *, bool);
    t.Function(find);
    sTest = &t;
    sGoalVirtuals.Copy("EEUGGather::vftable", 40);
    Replace(t, "FUN_0062fb49", Granaries);
    Watch(t, "EEUnitClass::FUN_00404aee", ":b");
    Watch(t, "EEComplexUnit::FUN_005e911a", "pi:b");
    Watch(t, "EEComplexUnit::FUN_00489d06", "u:d");
    Watch(t, "EEComplexUnit::FUN_00406d5e", "u:d");
    while (t.Case(60000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sGoalVirtuals.Give((EEUnitGoal *)sGather);
        sGather->mKind = t.OneIn(5) ? 3 : kGoalGather;
        sGather->mStorageTarget = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(1, 5)];
        sGather->mResourceTarget = t.OneIn(4) ? NULL : (EEUnit *)sThings[t.Random(1, 5)];
        unit->mCurrentGoal = t.OneIn(4) ? NULL : (EEUnitGoal *)sGather;
        unit->mClass->mClassType = t.OneIn(2) ? kClassLandCitizen : kClassNavalCitizen;
        for (S32 i = 1; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            // those of a farm's list are complex, others may not be
            thing->mComplexUnit = thing;
            thing->mClass->mIndex = sIndices[t.Random(0, 4)];
            thing->mClass->mClassType = t.OneIn(2) ? (S32)kClassBuilding : 1;
            ((RTSUnit *)thing)->mNext = i + 1 < kThings ? (RTSUnit *)(EEUnit *)(EEComplexUnit *)sThings[i + 1] : NULL;
        }
        unit->mPlayer->mFirstUnit = t.OneIn(8) ? NULL : (RTSUnit *)(EEUnit *)(EEComplexUnit *)sThings[1];
        PutThing(t, (sCitizen->*find)(unit, t.OneIn(2)));
        t.Put(unit->mResource);
        t.Put(unit->mResourceAmount);
    }
}

DIFFTEST(CitizenResource, "EEUCBasicCitizen::FUN_005fef27")
{
    static Made<EEUCBasicCitizen> sCitizen;
    static Made<EEAIPathArea> sAreas[2];
    static const S32 sIndices[] = { 42, 55, 7 };
    EEUnit *(EEUCBasicCitizen::*find)(EEComplexUnit *, EEUnit *, EEUnit *, S32, U32, std::vector<EEUnit *> &, bool);
    EEAIContinentManager *continents;
    t.Function(find);
    sTest = &t;
    t.Find("DAT_00917bc8", continents);
    sAreas[0]->mID = 1;
    sAreas[1]->mID = 2;
    sOthers[0] = (EEAIPathArea *)sAreas[0];
    sOthers[1] = (EEAIPathArea *)sAreas[1];
    continents->mWidth = kSize;
    continents->mHeight = kSize;
    Watch(t, "EEUnit::FUN_00616255", "uiibb:b");
    Watch(t, "EEUnit::FUN_00545a2a", "u:d");
    Watch(t, "EEAIContinentManager::FUN_004256be", "uii:b");
    Watch(t, "EEAIContinentManager::FUN_00425f16", "t:o");
    Watch(t, "EEUCBasicCitizen::FUN_005ff7ef", "uiiiiL:v");
    Watch(t, "EEUCBasicCitizen::FUN_005ffe43", "uu:b");
    while (t.Case(30000)) {
        MakeWorld(t);
        std::vector<EEUnit *> tried;
        sPhysics->mRandom = URandom(t.Random());
        sCitizen->mClassType = t.OneIn(2) ? kClassLandCitizen : kClassNavalCitizen;
        for (S32 i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            Stand(t, thing);
            thing->mTileX = t.Random(3, 5);
            thing->mTileY = t.Random(3, 5);
            thing->mComplexUnit = thing;
            thing->mLink = t.OneIn(2) ? NULL : (RTSUnitLink *)sNodes;
            thing->mResource = t.Random(1, 3);
            thing->mClass->mFamily = t.OneIn(2) ? t.Random(17, 18) : 1;
            thing->mClass->mIndex = sIndices[t.Random(0, 2)];
            thing->mClass->mClassType = t.OneIn(4) ? 1 : kClassNaval;
            thing->mClass->mField_194 = t.Random(1, 2);
            RTSTile *tile = sMap->GetTile(t.Random(2, 6), t.Random(2, 6));
            sNodes[i].mUnit = t.OneIn(10) ? NULL : thing;
            sNodes[i].mNext = tile->mFirstUnit;
            tile->mFirstUnit = &sNodes[i];
        }
        if (t.OneIn(3))
            tried.push_back(sThings[t.Random(1, 5)]);
        PutThing(t, (sCitizen->*find)(sThings[0], sThings[t.Random(0, 1)], t.OneIn(4) ? NULL : (EEUnit *)sThings[2],
                                      t.Random(1, 4), t.Random(1, 3), tried, t.OneIn(2)));
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

// ---- who stands near a gate ----

DIFFTEST(GateOpens, "EEUCGate::FUN_00602ecd")
{
    static Made<EEUCGate> sGate;
    static Made<EEUnitSet> sSet;
    EEUnitSetManager *sets;
    bool (EEUCGate::*isNear)(EEComplexUnit *);
    t.Function(isNear);
    sTest = &t;
    t.Find("DAT_00917570", sets);
    for (S32 i = 0; i < 99; i++)
        sets->mSets.push_back(i == 98 ? (EEUnitSet *)sSet : NULL);
    sUnitVirtuals.Copy("EEComplexUnit::vftable", 60);
    sUnitVirtuals.Set(23, Watch("middle", "L:v"));
    Replace(t, "FUN_00635f39", (void *)SomeUnits);
    Watch(t, "EEUnitSet::FUN_0052bfa4", "i:b");
    Watch(t, "EEComplexUnit::FUN_00406d5e", "u:f");
    while (t.Case(40000)) {
        MakeWorld(t);
        for (S32 i = 0; i < kThings; i++) {
            sUnitVirtuals.Give((EEUnit *)(EEComplexUnit *)sThings[i]);
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUpgrade->mSpeed = t.OneIn(4) ? 0.0f : 1.0f;
            sThings[i]->mClass->mTerrain = (unsigned char)t.Random(0, 7);
            sThings[i]->mClass->mInnerCollisionSphere = t.RandomFloat(-6.0f, 1.0f);
        }
        sThings[0]->mUnknown1d0 = sThings[1];
        sThings[1]->mUnknown1d0 = sThings[2];
        t.Put((sGate->*isNear)(sThings[0]));
    }
}

// ---- hangars ----

template <class T>
static void FindsPlane(Test &t)
{
    static Made<T> sBuilding;
    static Made<EEGoalQueueContainer> sOthers[kThings][4];
    static Made<EEUGExplore> sExplore;
    static Virtuals sOther[2];
    bool (T::*find)(EEComplexUnit *);
    t.Function(find);
    WatchUnit(t);
    sPlayerVirtuals.Fill(SometimesTrue);
    sClassVirtuals.Fill(Watch("enter", "u:v"));
    sGoalVirtuals.Copy("EEUGAttackUnit::vftable", 40);
    sOther[0].Copy("EEUGExplore::vftable", 40);
    sOther[1].Copy("EEUGGather::vftable", 40);
    Watch(t, "EEGoalQueueContainer::FUN_005f5b1c", ":b");
    Watch(t, "EEGoalQueueContainer::FUN_005f5ac9", ":v");
    Watch(t, "EEComplexUnit::FUN_005efc7c", ":n");
    Watch(t, "EEComplexUnit::FUN_005efc8e", ":v");
    while (t.Case(20000)) {
        static const S32 sFamilies[] = { 5, 20, 1 };
        MakeWorld(t);
        S32 kind = t.Random(0, 2);
        (kind == 2 ? sGoalVirtuals : sOther[kind]).Give((EEUnitGoal *)sExplore);
        for (S32 i = 0; i < 3; i++)
            sPlayerVirtuals.Give((EEPlayer *)sPlayers[i]);
        for (S32 j = 0; j < kThings; j++) {
            EEComplexUnit *thing = sThings[j];
            for (S32 k = 0; k < 4; k++) {
                sOthers[j][k].Clear();
                if (t.OneIn(3))
                    sOthers[j][k]->mGoals.push_back((EEUnitGoal *)sExplore);
            }
            ((U32 *)&thing->mGoalQueues)[1] = (U32)(EEGoalQueueContainer *)sOthers[j][0];
            ((U32 *)&thing->mGoalQueues)[2] = (U32)((EEGoalQueueContainer *)sOthers[j][0] + 4);
            sClassVirtuals.Give((EEUnitClass *)sClasses[j]);
            thing->mClass->mFamily = sFamilies[t.Random(0, 2)];
            thing->mUpgrade->mHitPoints = 2;
            thing->mHitPoints = t.OneIn(4) ? 1 : 2;
            thing->mUnitID = j;
            thing->mUnknown294 = -1;
            thing->mUnknown341 = t.OneIn(2);
            thing->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)sExplore;
            thing->GetPlayer()->mComputerPlayer = t.OneIn(2) ? NULL : (EEComputerPlayer *)1;
        }
        for (S32 p = t.Random(0, 3); p > 0; p--)
            sThings[0]->mUnknown6c.push_back(sThings[p]);
        t.Put((sBuilding->*find)(sThings[0]));
        t.Put(sThings[0]->mUnknown294);
    }
}

DIFFTEST(BuildingLaunches, "EEUCBuilding::FUN_00600a5c") { FindsPlane<EEUCBuilding>(t); }
DIFFTEST(CarrierLaunches, "EEUCNavalBuilding::FUN_00600a5c") { FindsPlane<EEUCNavalBuilding>(t); }

DIFFTEST(BuildingTiles, "EEUCBuilding::FUN_00620a1c")
{
    static Made<EEUCBuilding> sBuilding;
    void (EEUCBuilding::*look)(EEUnit *, std::vector<U2DPoint<S32> > *, S32, bool);
    t.Function(look);
    sTest = &t;
    Watch(t, "EEUCBuilding::FUN_00600e64", "ii:r");
    Watch(t, "EEUnitClass::FUN_00620a1c", "upib:v");
    Watch(t, "FUN_00630c57", "_iiiiipb:v");
    while (t.Case(20000)) {
        MakeWorld(t);
        std::vector<U2DPoint<S32> > tiles;
        tiles.push_back(U2DPoint<S32>(1, 2));
        sBuilding->mIndex = t.OneIn(4) ? 7 : 66;
        S32 parts = t.Random(1, 4);
        for (S32 i = 0; i < parts; i++) {
            sThings[i]->mComplexUnit = sThings[i];
            sThings[i]->mUnknown1cc = i > 0 ? (EEComplexUnit *)sThings[i - 1] : NULL;
            sThings[i]->mTileX = t.Random(-3, 100);
            sThings[i]->mTileY = t.Random(-3, 100);
        }
        (sBuilding->*look)(sThings[parts - 1], &tiles, t.Random(0, 5), t.OneIn(2));
        t.Put((U32)tiles.size());
    }
}

// ---- how units get out of a transport ----

DIFFTEST(TransportGetsOut, "EEUCTransport::FUN_006092f3")
{
    static Made<EEUCTransport> sTransport;
    static const S32 sTypes[] = { kClassLandTransport, kClassFortress, 1, 1 };
    static const S32 sIndices[] = { kUnitSiegeTower, kUnitHeavySiegeTower, 7, 7 };
    bool (EEUCTransport::*can)(EEComplexUnit *, EEComplexUnit *, const U2DPoint<S32> *, const U2DPoint<S32> *,
                               const U2DPoint<S32> *);
    t.Function(can);
    sTest = &t;
    Replace(t, "EEAIContinentManager::FUN_00412f4c", AreaOf);
    Watch(t, "EEMap::FUN_0051200b", "iiL:v");
    Watch(t, "EEComplexUnit::FUN_005f033a", "lb:v");
    Watch(t, "EEComplexUnit::FUN_0060a86b", "l:d");
    Watch(t, "FUN_00635924", "_utib:f");
    while (t.Case(50000)) {
        MakePlaces(t);
        U2DPoint<S32> places[3];
        for (S32 i = 0; i < 3; i++)
            places[i].SetXY(t.Random(0, 8), t.Random(0, 8));
        sTransport->mClassType = sTypes[t.Random(0, 3)];
        sTransport->mIndex = sIndices[t.Random(0, 3)];
        sTransport->mField_3a8 = t.OneIn(2) ? t.RandomFloat(0.0f, 1.0f) : t.RandomFloat(1.0f, 9.0f);
        bool isLand = sTransport->mClassType != 1;
        t.Put((sTransport->*can)(!isLand && t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0], sThings[1],
                                 &places[0], &places[1], &places[2]));
    }
}

static Made<EEAIContinent> sContinents[2];
static Virtuals sContinentVirtuals;

static EEAIContinent *__fastcall ContinentOf(void *, void *, S32 x, S32 y)
{
    sTest->Put(x);
    sTest->Put(y);
    return sContinents[sTest->Random(0, 1)];
}
static void SomeTiles(std::vector<U2DPoint<S32> > &tiles)
{
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, 2), sTest->Random(0, 2)));
}
static void __fastcall Shore(EEAIContinent *continent, void *, U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put((U32)continent->mNumber);
    sTest->Put((U32)area);
    SomeTiles(tiles);
}
static void Nearer(EEUnit *container, const U2DPoint<S32> &tile, const U2DPoint<S32> &toward,
                              bool onWater, float &nearest, U2DPoint<S32> &place)
{
    PutThing(*sTest, container);
    sTest->Put(&tile, 8);
    sTest->Put(&toward, 8);
    sTest->Put(onWater);
    sTest->Put(nearest);
    sTest->Put(&place, 8);
    nearest = nearest + 1.0f;
    place = tile;
}

DIFFTEST(TransportMeets, "EEUCTransport::FUN_00609869")
{
    static Made<EEUCTransport> sTransport;
    static bool sConnected[4];
    void (EEUCTransport::*meet)(EEUnit *, const U2DPoint<S32> &, const U2DPoint<S32> &, const U2DPoint<S32> &, bool,
                                U2DPoint<S32> &);
    EEAIContinentManager *continents;
    t.Function(meet);
    sTest = &t;
    t.Find("DAT_00917bc8", continents);
    continents->mUnknownfc = sConnected;
    continents->mContinentCount = 2;
    sContinentVirtuals.Fill(Shore);
    Replace(t, "EEAIContinentManager::FUN_0041c537", ContinentOf);
    Replace(t, "FUN_0060979a", Nearer);
    Watch(t, "EEAIContinentManager::FUN_00425f9f", "ti:r");
    Watch(t, "EEAIContinentManager::FUN_004264bc", "iis:b");
    Watch(t, "FUN_006096df", "_uttbT:v");
    Watch(t, "EEUCTransport::FUN_00609c7b", "utttbT:f");
    while (t.Case(60000)) {
        MakePlaces(t);
        for (S32 i = 0; i < 4; i++)
            sConnected[i] = t.OneIn(2);
        for (S32 j = 0; j < 2; j++) {
            sContinentVirtuals.Give((EEAIContinent *)sContinents[j]);
            sContinents[j]->mNumber = (U16)j;
        }
        U2DPoint<S32> places[3];
        for (S32 k = 0; k < 3; k++)
            places[k].SetXY(t.Random(0, 2), t.Random(0, 2));
        U2DPoint<S32> place(-5, -6);
        (sTransport->*meet)(sThings[0], places[0], places[1], places[2], t.OneIn(2), place);
        t.Put(&place, 8);
    }
}

static void WayTiles(S32 x, S32 y, S32 toX, S32 toY, std::vector<U2DPoint<S32> > &tiles, bool first, bool second)
{
    S32 numbers[] = { x, y, toX, toY, first, second };
    sTest->Put(numbers, sizeof(numbers));
    SomeTiles(tiles);
}

DIFFTEST(NavalTransportLands, "EEUCNavalTransport::FUN_00608e52")
{
    static Made<EEUCNavalTransport> sTransport;
    void (EEUCNavalTransport::*land)(EEUnit *, const U2DPoint<S32> *, U2DPoint<S32> *, U2DPoint<S32> *, U2DPoint<S32> *);
    t.Function(land);
    sTest = &t;
    Replace(t, "FUN_0063379d", WayTiles);
    Watch(t, "FUN_00629759", "_pipbp:b");
    Watch(t, "EEUCTransport::FUN_00609869", "utttbT:v");
    Watch(t, "EEUCTransport::FUN_00609523", "uttT:v");
    Watch(t, "EEUCTransport::FUN_006092f3", "uuttt:b");
    while (t.Case(50000)) {
        MakePlaces(t);
        U2DPoint<S32> places[4];
        for (S32 k = 0; k < 4; k++)
            places[k].SetXY(t.Random(0, 8), t.Random(0, 8));
        sTransport->mField_3a8 = t.RandomFloat(1.0f, 12.0f);
        sThings[0]->mUnknown6c.push_back(sThings[1]);
        (sTransport->*land)(sThings[0], &places[0], &places[1], &places[2], &places[3]);
        t.Put(places, sizeof(places));
    }
}

// ---- a plane leaves its hangar ----

static Made<EEGraphicObject> sGraphic;
static EEGraphicObject *__fastcall GraphicOf(EEUnit *) { return sGraphic; }

DIFFTEST(BuildingLets, "EEUCBuilding::FUN_0060147b")
{
    static const S32 sFamilies[] = { 5, 20, 1 };
    static Made<EEUCBuilding> sBuilding;
    static Made<EEGoalQueueContainer> sOthers[kThings][4];
    static Made<EEUGAttackUnit> sOrders[3];
    static Made<EEUGAttackUnit> sCopy;
    static Made<ModelPoints_00570597> sMount;
    static Made<ModelPoint_004d4d8e> sPoint;
    static Made<EEAirTrafficControl> sControl;
    static Virtuals sLocationGoal;
    static Virtuals sCopied;
    void (EEUCBuilding::*launch)(EEComplexUnit *);
    t.Function(launch);
    WatchUnit(t);
    sPlayerVirtuals.Fill(SometimesTrue);
    sClassVirtuals.Fill(Watch("enter", "u:v"));
    sUnitVirtuals.Fill(GraphicOf);
    sCopied.Fill(Watch("copied", "p:v"));
    void *made = Watch("made", "p:v");
    for (S32 m = 0; m < 0x100; m++)
        sMade[m] = (U32)made;
    sGoalVirtuals.Copy("EEUGAttackUnit::vftable", 40);
    sLocationGoal.Copy("EEUGLocation::vftable", 40);
    void *copy = Watch("copy", ":g");
    void *place = Watch("place", "L:v");
    void *can = Watch("can", "u:b");
    sGoalVirtuals.Set(4, copy);
    sGoalVirtuals.Set(10, place);
    sGoalVirtuals.Set(28, can);
    sLocationGoal.Set(4, copy);
    sLocationGoal.Set(10, place);
    sLocationGoal.Set(28, can);
    sGiven = (EEUGAttackUnit *)sCopy;
    Watch(t, "??0EEUGLocation@@QAE@ABVGE2DPoint@@_N11M1E@Z", "xbbbfbb:h");
    Watch(t, "??0EEUGLocation@@QAE@ABVGE3DPoint@@_N11M1E@Z", "lbbbfbb:h");
    Watch(t, "EEComplexUnit::FUN_005ec40d", "i:u");
    Watch(t, "EEComplexUnit::FUN_005ef068", "im:w");
    Watch(t, "EEComplexUnit::FUN_005e9664", "i:v");
    Watch(t, "EEComplexUnit::FUN_005f0755", "u:v");
    Watch(t, "EEComplexUnit::FUN_005efc7c", ":n");
    Watch(t, "EEComplexUnit::FUN_005efc8e", ":v");
    Watch(t, "ModelPoint_004d4d8e::FUN_004d4ec4", "imL:v");
    Watch(t, "EEAirTrafficControl::FUN_00542b1e", "u:v");
    while (t.Case(5000)) {
        S32 i;
        MakeWorld(t);
        sCopied.Give((EEUnitGoal *)sCopy);
        for (i = 0; i < 3; i++) {
            sPlayerVirtuals.Give((EEPlayer *)sPlayers[i]);
            sPlayers[i]->mAirTrafficControls[0] = sControl;
            sPlayers[i]->mAirTrafficControls[1] = sControl;
            (t.OneIn(3) ? sLocationGoal : sGoalVirtuals).Give((EEUnitGoal *)sOrders[i]);
            sOrders[i]->mTargetUnit = sThings[t.Random(1, 5)];
        }
        sGraphic.Clear();
        sMount.Clear();
        if (t.OneIn(2))
            sMount->mPoints.push_back(sPoint);
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *thing = sThings[i];
            Stand(t, thing);
            sUnitVirtuals.Give((EEUnit *)thing);
            sClassVirtuals.Give((EEUnitClass *)sClasses[i]);
            for (S32 k = 0; k < 4; k++) {
                sOthers[i][k].Clear();
                for (S32 g = t.OneIn(2) ? 0 : t.Random(1, 3); g > 0; g--)
                    sOthers[i][k]->mGoals.push_back((EEUnitGoal *)sOrders[t.Random(0, 2)]);
            }
            ((U32 *)&thing->mGoalQueues)[1] = (U32)(EEGoalQueueContainer *)sOthers[i][0];
            ((U32 *)&thing->mGoalQueues)[2] = (U32)((EEGoalQueueContainer *)sOthers[i][0] + 4);
            thing->mClass->mFamily = sFamilies[t.Random(0, 2)];
            thing->mClass->mClassType = t.OneIn(5) ? 1 : kClassAirplane;
            thing->mClass->mField_344 = t.Random(1, 2);
            thing->mClass->mField_1d4 = t.RandomFloat(1.0f, 5.0f);
            thing->mUpgrade->mField_e8 = t.RandomFloat(0.5f, 2.0f);
            thing->mUnknown26c = t.Random(0, 3);
            thing->mUnknown294 = t.OneIn(10) ? -1 : t.Random(0, 5);
            thing->mUnknown341 = t.OneIn(3);
            thing->mAnimation = t.Random(0, 2);
            thing->mCurrentGoal = t.OneIn(2) ? NULL : (EEUnitGoal *)sOrders[t.Random(0, 2)];
        }
        for (i = 0; i < 3; i++)
            sGraphic->mWeaponMounts[i] = t.OneIn(3) ? NULL : (ModelPoints_00570597 *)sMount;
        sThings[0]->mClass->mIndex = t.OneIn(3) ? 7 : 126;
        sBuilding->mField_194 = t.Random(1, 4);
        (sBuilding->*launch)(sThings[0]);
        for (i = 0; i < kThings; i++) {
            PutUnit(t, sThings[i]);
            t.Put(sThings[i]->mModel.mScale);
        }
    }
}
