// What a unit does as it enters a state of its script, and which of the
// triggers are true, for every word of the language and some that aren't. All
// that the two functions call is replaced by functions that note what they get
// and answer at random.
#include "Replace.h"
#include "SmallWorld.h"

#define private public
#include "../../src/ee/DbCPBehavior.h"
#include "../../src/ee/DbFamily.h"
#include "../../src/ee/EEAnimal.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EEGraphicObject.h"
#include "../../src/ee/EEHerd.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGHealUnit.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/EEUnitBehavior.h"
#include "../../src/ee/EEWorldTable.h"
#include "../../src/ee/UnitAIWords.h"
#undef private

static Test *sRun;
static void *sClassSlots[56];
static void *sGoalSlots[32];
static void *sUnitSlots[40];
static void *sPlayerSlots[72];
static U32 sGoals[4][32];
static Made<EEUnitAction> sAction;
static Made<EEUnitBehavior> sBehavior;
static Made<EEHerd> sHerd;
static Made<EEAnimal> sAnimal;
static Made<EEComputerPlayer> sComputer;
static Made<EEGraphicObject> sGraphic;
static float sFamilies[4][4];
static float *sFamilyRows[4];
static GETerrainMesh::GETMTileRow sRows[4];

// the unit's lists, which are cleared for each case but keep their memory
static std::deque<EEWaypoint> sWaypoints;
static std::vector<EEGoalQueueContainer> sQueues;

static void PutThing(void *thing)
{
    S32 i;
    for (i = 0; i < kThings && (void *)(EEComplexUnit *)sThings[i] != thing; i++)
        ;
    sRun->Put(thing == NULL ? -1 : i);
}

static S32 Note(const char *name, void *thing)
{
    sRun->Put(name);
    PutThing(thing);
    return RandomBool(*sRun);
}

// what a virtual function of the class, the goal, the unit or the player gets
template <int kSlot>
struct Virtual {
    static S32 __fastcall None(void *) { sRun->Put(kSlot); return RandomBool(*sRun); }
    static S32 __fastcall One(void *, int, void *a)
    {
        sRun->Put(kSlot);
        PutThing(a);
        return RandomBool(*sRun);
    }
    static S32 __fastcall Value(void *, int, U32 a) { sRun->Put(kSlot); sRun->Put(a); return 0; }
    static S32 __fastcall Two(void *, int, void *a, U32 b)
    {
        sRun->Put(kSlot);
        PutThing(a);
        sRun->Put(b);
        return sRun->OneIn(4);
    }
    static S32 __fastcall Three(void *, int, bool a, bool b, bool c)
    {
        sRun->Put(kSlot);
        sRun->Put(a);
        sRun->Put(b);
        sRun->Put(c);
        return 0;
    }
    static S32 __fastcall Number(void *) { sRun->Put(kSlot); return sRun->Random(0, 6) * 500; }
};

static EEGraphicObject *__fastcall GraphicOf(void *) { return sGraphic; }

// the unit's functions
static void __fastcall NoteEnd(void *unit) { Note("end", unit); }
static void __fastcall NoteStop(void *unit) { Note("stop", unit); }
static void __fastcall NoteDrop(void *unit)
{
    Note("drop", unit);
    if (sRun->OneIn(3))
        ((EEComplexUnit *)unit)->mWaypoints.clear();
}
static void __fastcall NoteOrder(void *unit, int, EEUnitGoal *goal, bool now, U32 queue)
{
    Note("order", unit);
    sRun->Put((U32)goal->mKind);
    sRun->Put(goal->mUnknown1c);
    if (goal->mKind == kGoalLocation || goal->mKind == kGoalHealUnit) {
        EEUGLocation *way = (EEUGLocation *)goal;
        sRun->Put(way->mLocation.GetX());
        sRun->Put(way->mLocation.GetY());
        sRun->Put(way->mLocation.GetZ());
        sRun->Put(way->mYaw);
        sRun->Put(way->mIsForcedMove);
        sRun->Put(way->mShouldFace);
        sRun->Put(way->mIsAutoWaypoint);
        sRun->Put((U32)way->mGroupPathState);
        if (goal->mKind == kGoalHealUnit)
            PutThing(((EEUGHealUnit *)goal)->mHealee);
    }
    sRun->Put(now);
    sRun->Put(queue);
}
static void __fastcall NoteDone(void *unit, int, U32 value) { Note("done", unit); sRun->Put(value); }
static void __fastcall NoteNext(void *unit, int, U32 queue) { Note("next", unit); sRun->Put(queue); }
static void __fastcall NoteState(void *unit, int, S32 state) { Note("state", unit); sRun->Put(state); }
static void __fastcall NoteHeight(void *unit, int, bool is) { Note("height", unit); sRun->Put(is); }
static void __fastcall NoteAnimation(void *unit, int, U32 animation, S32 time, bool is)
{
    Note("animation", unit);
    sRun->Put(animation);
    sRun->Put(time);
    sRun->Put(is);
    ((EEComplexUnit *)unit)->mAnimation = animation;
}
static EEComplexUnit *__fastcall Attacker(void *unit) { return Note("attacker", unit) ? sThings[2] : (EEComplexUnit *)NULL; }
static S32 __fastcall HasWay(void *unit, int, void *other) { S32 is = Note("way", unit); PutThing(other); return is; }
static S32 __fastcall GoesOn(void *unit) { return Note("goes on", unit); }
static float __fastcall SpeedOf(void *unit) { Note("speed", unit); return sRun->OneIn(3) ? 0.1f : sRun->RandomFloat(0.0f, 0.2f); }
static float __fastcall FarFrom(void *unit, int, void *other)
{
    Note("far from", unit);
    PutThing(other);
    return (float)sRun->Random(0, 4);
}
static float __fastcall FarFromPoint(void *unit, int, const GE3DPoint &point)
{
    Note("far from point", unit);
    sRun->Put(point.GetX());
    sRun->Put(point.GetY());
    sRun->Put(point.GetZ());
    return (float)sRun->Random(0, 9);
}

// the others'
static void __fastcall NoteUnselect(void *, int, void *unit) { Note("unselect", unit); }
static void __fastcall NoteDelete(void *player, int, void *unit, bool again)
{
    Note("delete", unit);
    sRun->Put((U32)((EEPlayer *)player)->mPlayerNumber);
    sRun->Put(again);
}
static void __fastcall NoteBack(void *, int, void *unit) { Note("hit back", unit); }
static void __fastcall NoteParent(void *, int, void *unit, bool is) { Note("parents", unit); sRun->Put(is); }
static S32 __fastcall TurnsTo(void *, int, void *unit) { return Note("turns", unit); }
static void __fastcall NoteForget(void *, int, void *unit, bool is) { Note("forget", unit); sRun->Put(is); }
static void __fastcall NoteValid(void *, int, void *unit) { Note("valid", unit); }
static S32 __fastcall FindsHealee(void *, int, void *unit, float distance, EEComplexUnit *&found)
{
    S32 is = Note("healee", unit);
    sRun->Put(distance);
    PutThing(found);
    if (is)
        found = sThings[3];
    return is;
}
static S32 __fastcall RandomNumber(void *, int, S32 low, S32 high)
{
    sRun->Put(low);
    sRun->Put(high);
    return sRun->Random(low, high);
}
static float __fastcall RandomShare(void *, int, float low, float high)
{
    sRun->Put(low);
    sRun->Put(high);
    return sRun->RandomFloat(low, high);
}
static S32 __fastcall MayLeave(void *, int, void *unit) { return Note("may leave", unit); }
static void AimAt(void *unit, EEUnit *&target, GE3DPoint &location, void *other)
{
    Note("aim", unit);
    PutThing(other);
    target = (EEComplexUnit *)sThings[4];
    location.SetXYZ((float)sRun->Random(0, 4), (float)sRun->Random(0, 4), (float)sRun->Random(0, 4));
}
static float FarTarget(void *unit, void *target, float x, float y)
{
    Note("far", unit);
    PutThing(target);
    sRun->Put(x);
    sRun->Put(y);
    return (float)sRun->Random(0, 9);
}
static S32 SeesEnemy(void *unit) { return Note("sees", unit); }
static S32 __fastcall IsSearching(void *, int, void *unit) { return Note("searching", unit); }
static S32 __fastcall NoneWaits(void *, int, void *unit) { return Note("none waits", unit); }
static EEUnit *TargetNear(void *unit) { return Note("near", unit) ? (EEComplexUnit *)sThings[5] : (EEUnit *)NULL; }
static EEUnit *TargetAt(void *unit, S32 x, S32 y, float share)
{
    S32 is = Note("target at", unit);
    sRun->Put(x);
    sRun->Put(y);
    sRun->Put(share);
    return is ? (EEComplexUnit *)sThings[5] : (EEUnit *)NULL;
}
static void __fastcall NoteAttack(void *, int, void *unit) { Note("attack", unit); }

static void ReplaceAll(Test &t)
{
    sRun = &t;
    // both sides begin without them
    memset(&sQueues, 0, sizeof(sQueues));
    sQueues.push_back(EEGoalQueueContainer(sThings[0]));
    memset(&sWaypoints, 0, sizeof(sWaypoints));
    Replace(t, "EEComplexUnit::FUN_005e974d", NoteEnd);
    Replace(t, "EEComplexUnit::FUN_005e9770", NoteStop);
    Replace(t, "EEComplexUnit::FUN_005eb119", NoteDrop);
    Replace(t, "EEComplexUnit::FUN_005f05bd", NoteOrder);
    Replace(t, "EEComplexUnit::FUN_005edf00", NoteDone);
    Replace(t, "EEComplexUnit::FUN_005eae25", NoteNext);
    Replace(t, "EEComplexUnit::FUN_005efcf0", NoteState);
    Replace(t, "EEComplexUnit::FUN_005ea17a", NoteHeight);
    Replace(t, "EEComplexUnit::FUN_005efd6d", NoteAnimation);
    Replace(t, "EEComplexUnit::FUN_005f1214", Attacker);
    Replace(t, "EEComplexUnit::FUN_005ecad0", HasWay);
    Replace(t, "EEComplexUnit::FUN_005f0844", GoesOn);
    Replace(t, "EEComplexUnit::FUN_0046123f", SpeedOf);
    Replace(t, "EEComplexUnit::FUN_00406d5e", FarFrom);
    Replace(t, "EEComplexUnit::FUN_0060a86b", FarFromPoint);
    Replace(t, "EEPlayer::FUN_00559e80", NoteUnselect);
    Replace(t, "RTSPlayer::FUN_0055fd76", NoteDelete);
    Replace(t, "EEPlayer::FUN_0055609b", NoteAttack);
    Replace(t, "EEHerd::FUN_0049ca4a", NoteBack);
    Replace(t, "EEHerd::FUN_0049dee8", NoteParent);
    Replace(t, "EEUGLocation::FUN_00614f52", TurnsTo);
    Replace(t, "EEPathManager::FUN_004a35aa", NoteForget);
    Replace(t, "EEUnitClass::FUN_006220e8", NoteValid);
    Replace(t, "EEUnitClass::FUN_00620a68", FindsHealee);
    Replace(t, "RTSPhysics::FUN_005531c2", RandomNumber);
    Replace(t, "RTSPhysics::FUN_005531a8", RandomShare);
    Replace(t, "EEUnitBehavior::FUN_004d6b5b", MayLeave);
    Replace(t, "FUN_00633413", AimAt);
    Replace(t, "FUN_00633541", FarTarget);
    Replace(t, "FUN_0062f730", SeesEnemy);
    Replace(t, "EEPathManager::FUN_004a14ce", IsSearching);
    Replace(t, "EEPathManager::FUN_004a151c", NoneWaits);
    Replace(t, "FUN_0062ebd2", TargetNear);
    Replace(t, "FUN_0062ebee", TargetAt);

    sClassSlots[0x10 / 4] = Virtual<0x10>::None;
    sClassSlots[0x44 / 4 - 1] = Virtual<0x40>::One;
    sClassSlots[0x54 / 4] = Virtual<0x54>::None;
    sClassSlots[0x68 / 4] = Virtual<0x68>::None;
    sClassSlots[0x74 / 4] = Virtual<0x74>::One;
    sClassSlots[0x98 / 4] = Virtual<0x98>::One;
    sClassSlots[0xc0 / 4] = Virtual<0xc0>::One;
    sClassSlots[0xc4 / 4] = Virtual<0xc4>::One;
    sClassSlots[0xc8 / 4] = Virtual<0xc8>::One;
    sClassSlots[0xcc / 4] = Virtual<0xcc>::One;
    sClassSlots[0xd0 / 4] = Virtual<0xd0>::One;
    sClassSlots[0xd4 / 4] = Virtual<0xd4>::One;
    sClassSlots[0xd8 / 4] = Virtual<0xd8>::One;
    sGoalSlots[0x2c / 4] = Virtual<0x12c>::Number;
    sGoalSlots[0x34 / 4] = Virtual<0x134>::Number;
    sGoalSlots[0x40 / 4] = Virtual<0x140>::One;
    sGoalSlots[0x60 / 4] = Virtual<0x160>::Value;
    sGoalSlots[0x64 / 4] = Virtual<0x164>::Two;
    sUnitSlots[0x54 / 4] = GraphicOf;
    sUnitSlots[0x60 / 4] = Virtual<0x260>::Three;
    sPlayerSlots[0xc8 / 4] = Virtual<0x3c8>::One;
}

static float Small(Test &t) { return t.OneIn(3) ? 0.0f : (float)t.Random(1, 3); }

static EEUnitGoal *MakeGoal(Test &t, S32 i)
{
    static const unsigned char kinds[] = { kGoalLocation, kGoalAttackUnit, kGoalAttackGround, kGoalBuildRepair,
                                           kGoalLoadTransport, kGoalPatrol, kGoalExplore, kGoalCastCalamity };
    EEUnitGoal *goal = (EEUnitGoal *)sGoals[i];
    memset(sGoals[i], 0, sizeof(sGoals[i]));
    *(void **)goal = sGoalSlots;
    goal->mKind = kinds[t.OneIn(3) ? 1 : t.OneIn(4) ? 3 : t.Random(0, 7)];
    goal->mUnknown1c = RandomBool(t);
    goal->mUnknown18 = t.Random(0, 3) * 500;
    if (goal->mKind == kGoalAttackUnit)
        ((EEUGAttackUnit *)goal)->mTargetUnit = (EEComplexUnit *)sThings[1];
    else if (goal->mKind == kGoalLocation)
        ((EEUGLocation *)goal)->mIsForcedMove = RandomBool(t);
    return goal;
}

static EEComplexUnit *MakeAll(Test &t)
{
    S32 i;
    static const S32 sTypes[] = { kClassLandCitizen, kClassNavalCitizen, 1, 4 };

    MakeWorld(t);
    sMap->mTerrainMesh.mTileRows = sRows;
    sMap->mTerrainMesh.mTileRowCount = 4;
    for (i = 0; i < 4; i++) {
        sRows[i].mStart = i;
        sRows[i].mLength = 2;
        sFamilyRows[i] = sFamilies[i];
        for (S32 j = 0; j < 4; j++)
            sFamilies[i][j] = RandomBool(t) ? 0.5f : 0.0f;
    }
    float ***families;
    DbCPBehaviorRow (*behaviors)[kCPBehaviorCount];
    EEWorldTable *world;
    t.Find("DAT_008d200c", families);
    t.Find("DAT_008cfa80", behaviors);
    t.Find("DAT_00917bb0", world);
    *families = sFamilyRows;
    EEWorld::DAT_00918300.mUnknownb99 = t.OneIn(4);
    sPhysics->mRandom = URandom(t.Random(1, 100000));
    sPhysics->mTime = RandomBool(t) ? t.Random(0, 4000) : t.Random(0, 8) * 500;
    static DbWorldRow sWorldRows[100];
    sWorldRows[78].field_0 = (float)t.Random(0, 4);
    ((DbWorldRow **)&world->mRows)[1] = sWorldRows;
    (*behaviors)[48].c = (float)t.Random(0, 4);
    sComputer->mAttackResponseRange = (float)t.Random(0, 4);
    sGraphic.Clear();
    for (i = 0; i < (S32)kAnimationCount; i++) {
        sGraphic->mFrameCounts[i] = t.Random(0, 2);
        sGraphic->mField_8c[i] = t.Random(0, 1000);
    }
    sBehavior.Clear();
    sBehavior->mField_6d = RandomBool(t);
    sBehavior->mField_6e = RandomBool(t);
    sBehavior->mField_6f = RandomBool(t);
    sBehavior->mField_70 = RandomBool(t);
    sAnimal.Clear();
    sAnimal->mField_bb = RandomBool(t);
    sAnimal->mField_bc = RandomBool(t);
    sAnimal->mField_bd = RandomBool(t);
    sHerd.Clear();
    sHerd->mUnknowna4 = sAnimal;
    for (i = 0; i < 3; i++) {
        *(void **)(EEPlayer *)sPlayers[i] = sPlayerSlots;
        sPlayers[i]->mComputerPlayer = RandomBool(t) ? (EEComputerPlayer *)sComputer : NULL;
        sPlayers[i]->mHumanPlayer = RandomBool(t) ? (EEHumanPlayer *)sGoals[0] : NULL;
    }
    for (i = 0; i < kThings; i++) {
        EEUnitClass *unitClass = sClasses[i];
        *(void **)unitClass = sClassSlots;
        unitClass->mClassType = sTypes[t.Random(0, 3)];
        unitClass->mFamily = t.Random(0, 3);
        unitClass->mAmmoType = t.Random(0, 3);
        unitClass->mTerrain = (unsigned char)t.Random(0, 7);
        unitClass->mAttack = t.Random(-1, 2);
        unitClass->mMinRange = Small(t);
        unitClass->mField_398 = Small(t);
        unitClass->mField_1a8 = t.Random(0, 2);
        unitClass->mField_1dc = t.Random(0, 2);
        unitClass->mField_19c = t.Random(0, 1);
        unitClass->mIsInSet9 = RandomBool(t);
        unitClass->mField_3b0 = RandomBool(t);
        sUpgrades[i]->mGraphic = sGraphic;
        sUpgrades[i]->mLineOfSight = Small(t);
        sUpgrades[i]->mAttack = Small(t);
        sUpgrades[i]->mField_219 = RandomBool(t);
        *(void **)(EEComplexUnit *)sThings[i] = sUnitSlots;
    }
    EEComplexUnit *unit = sThings[0];
    memcpy(&unit->mGoalQueues, &sQueues, sizeof(sQueues));
    memcpy(&unit->mWaypoints, &sWaypoints, sizeof(sWaypoints));
    unit->mWaypoints.clear();
    for (i = t.Random(0, 2); i > 0; i--)
        unit->mWaypoints.push_back(EEWaypoint());
    unit->mGoalQueues[0].mGoals.clear();
    for (i = t.Random(0, 2); i > 0; i--)
        unit->mGoalQueues[0].mGoals.push_back(t.OneIn(5) ? NULL : MakeGoal(t, i));
    unit->mCurrentGoal = t.OneIn(4) ? NULL : MakeGoal(t, 0);
    unit->mUnknown1ec = t.OneIn(4) ? NULL : RandomBool(t) ? MakeGoal(t, 3) : unit->mCurrentGoal;
    unit->mAction = t.OneIn(20) ? NULL : (EEUnitAction *)sAction;
    unit->mBehavior = sBehavior;
    unit->mUnknown200 = RandomBool(t) ? (EEHerd *)sHerd : NULL;
    unit->mUnknown1dc = RandomBool(t) ? (EEComplexUnit *)sThings[2] : NULL;
    unit->mUnknown1d8 = RandomBool(t) ? (EEComplexUnit *)sThings[3] : NULL;
    unit->mUnknown1d0 = RandomBool(t) ? (EEComplexUnit *)sThings[4] : NULL;
    sThings[4]->mUnknown1d0 = RandomBool(t) ? (EEComplexUnit *)sThings[5] : NULL;
    if (t.OneIn(4))
        unit->mUnknown20c = (EEComplexUnit *)sThings[5];
    unit->mAnimation = t.OneIn(3) ? t.Random(0, 13) : t.OneIn(2) ? t.Random(7, 8) : t.OneIn(2) ? 2 : 13;
    unit->mCurrentPhysicsAction = t.Random(0, 6);
    unit->mTileX = t.Random(0, 5);
    unit->mTileY = t.Random(0, 5);
    GETransformation at;
    at.SetOrientationYPR(t.RandomFloat(-3.0f, 3.0f), t.RandomFloat(-0.5f, 0.5f), 0.0f);
    at.SetPosition(t.RandomFloat(0.0f, 5.0f), t.RandomFloat(0.0f, 5.0f), t.RandomFloat(-1.0f, 1.0f));
    unit->mModel.SetLocation(at);
    unit->mUnknown118 = GE3DPoint(t.RandomFloat(0.0f, 5.0f), t.RandomFloat(0.0f, 5.0f), 0.0f);
    unit->mUnknown214 = RandomBool(t) ? -10000.0f : t.RandomFloat(-3.0f, 3.0f);
    unit->mCruiseAltitude = Small(t);
    unit->mUnknown22c = Small(t);
    unit->mVelocity = t.OneIn(3) ? 0.0f : t.RandomFloat(-0.5f, 2.0f);
    unit->mGrowthRate = t.OneIn(3) ? 1.0f : t.RandomFloat(0.5f, 1.5f);
    unit->mCollisionResolutionCount = t.RandomFloat(1000.0f, 8000.0f);
    unit->mUnknown29c = t.Random(0, 2);
    unit->mReloadTime = t.Random(0, 1);
    unit->mRottingAwayTime = t.Random(0, 1);
    unit->mUnknown2ac = t.Random(-1, 1);
    unit->mUnknown2fc = t.Random(0, 2);
    unit->mCollisionState = (U16)t.Random(0, 2);
    unit->mUnknown337 = RandomBool(t);
    unit->mUnknown33e = RandomBool(t);
    unit->mUnknown33f = RandomBool(t);
    return unit;
}

static void PutAll(EEComplexUnit *unit)
{
    sRun->Put((U32)unit->mWaypoints.size());
    sRun->Put((U32)unit->mGoalQueues[0].mGoals.size());
    // without the lists, which keep their memory from case to case
    memcpy(&sWaypoints, &unit->mWaypoints, sizeof(sWaypoints));
    U32 copy[(sizeof(EEComplexUnit) + 3) / 4];
    memcpy(copy, unit, sizeof(EEComplexUnit));
    memset(&((EEComplexUnit *)copy)->mWaypoints, 0, sizeof(unit->mWaypoints));
    memset(&((EEComplexUnit *)copy)->mGoalQueues, 0, sizeof(unit->mGoalQueues));
    sRun->Put(copy, sizeof(EEComplexUnit));
    sRun->Put(((U32 *)(EEComplexUnit *)sThings[3])[1]);
}

DIFFTEST(UnitStates, "EEUnitClass::FUN_0061ad41")
{
    static const U32 ranges[][2] = {
        { 2000, 2032 }, { 4028, 4032 }, { 4999, 5003 }, { 5999, 6006 }, { 7999, 8023 }, { 8999, 9007 }, { 10002, 10007 },
        { 11000, 11003 }, { 11999, 12013 }, { 15999, 16003 }, { 0, 1 }
    };
    void (EEUnitClass::*enter)(EEComplexUnit *);
    t.Function(enter);
    ReplaceAll(t);
    while (t.Case(10000)) {
        EEComplexUnit *unit = MakeAll(t);
        S32 range = t.Random(0, 10);
        sAction->mState = t.Random(ranges[range][0], ranges[range][1]);
        if (sAction->mState == kStateAnimalParentalVengance)
            unit->mUnknown200 = sHerd;
        if (sAction->mState == kStatePrepareToMove && unit->mCurrentGoal == NULL)
            unit->mCurrentGoal = MakeGoal(t, 0);
        (sClasses[0]->*enter)(unit);
        PutAll(unit);
    }
}

DIFFTEST(UnitTriggers, "EEUnitClass::FUN_0061b677")
{
    static const U32 ranges[][2] = {
        { 2028, 2057 }, { 4007, 4009 }, { 4999, 5031 }, { 5990, 6010 }, { 7999, 8035 }, { 8999, 9025 }, { 10990, 11010 },
        { 11995, 12015 }, { 15995, 16010 }, { 17995, 18010 }, { 18990, 19015 }, { 19990, 20005 }
    };
    S32 (EEUnitClass::*is)(EEComplexUnit *, U32);
    t.Function(is);
    ReplaceAll(t);
    while (t.Case(20000)) {
        EEComplexUnit *unit = MakeAll(t);
        S32 range = t.Random(0, 11);
        U32 trigger = t.Random(ranges[range][0], ranges[range][1]);
        if (t.OneIn(4))                 // the two with the most to them
            trigger = RandomBool(t) ? kTriggerObstacleDetected : kTriggerShouldIRetaliate;
        if (trigger == kTriggerShouldIRetaliate && t.Random(0, 4) != 0) {
            unit->mUnknown1dc = sThings[2];
            sBehavior->mField_6e = true;
            if (unit->mUnknown1ec != NULL)
                unit->mUnknown1ec->mUnknown1c = false;
        }
        t.Put(trigger);
        t.Put((sClasses[0]->*is)(unit, trigger));
        PutAll(unit);
    }
}
