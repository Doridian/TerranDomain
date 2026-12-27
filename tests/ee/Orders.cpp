// What a group's order is for each of its units, and other functions that go by
// orders. The units, their classes and the goals are made up; what they are told
// is written down.
#include "Watch.h"

#define private public
#include "../../src/ee/DbFamily.h"
#include "../../src/ee/EEActiveGroup.h"
#include "../../src/ee/EEAEManager.h"
#include "../../src/ee/EEAirTrafficControl.h"
#include "../../src/ee/EEAreaEffect.h"
#include "../../src/ee/EEFleeFromLocationScreen.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUCUpgradeTable.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/EEPPatrolGroup.h"
#include "../../src/ee/EEUGAttackGround.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/EEUGBuildRepair.h"
#include "../../src/ee/EEUGExplore.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/EEUGHealUnit.h"
#include "../../src/ee/EEUGLoadGarrison.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUGPatrol.h"
#include "../../src/ee/UnitAIWords.h"
#undef private

const S32 kAirport = 66;                                       // rows of dbobjects
const S32 kEnterpriseCarrier = 126;
const S32 kNexusCarrier = 127;
const U32 kQueueSize = sizeof(EEGoalQueueContainer);

static Made<EEActiveGroup> sGroup;
static Made<EEUGGather> sGather;
static Made<EEUGAttackGround> sGround;
static Made<EEUGAttackUnit> sAttack;
static Made<EEUGHealUnit> sHeal;
static Made<EEUGExplore> sExplore;
static Made<EEUGExplore> sCopy;
static Made<EEUGPatrol> sPatrol;
static Made<EEPPatrolGroup> sFlags;
static Made<EEUGGather> sCurrent[kThings];
static U32 sQueues[kThings][4 * kQueueSize / 4];
static float sShares[18][2];                                    // by family and kind of ammunition
static float *sShareRows[18];

static void WatchGoal(Virtuals &virtuals, const char *table)
{
    virtuals.Copy(table, 40);
    virtuals.Set(4, Watch("copy", ":g"));
}

DIFFTEST(GroupStarts, "EEActiveGroup::FUN_005dd463")
{
    static const U32 sOrders[] = { kStateDisband, kStateDropoffResource, kStateGatherResource, kStateAttackLocation,
                                   kStateAttackEnemyUnit, kStateHealUnit, kStateUnloadTransport, kStatePrepareToMove,
                                   kStateFindUnexploredArea, kStateMoveToNextPatrolPoint, 1 };
    static Virtuals sGroupTable, sGatherTable, sGroundTable, sAttackTable, sHealTable, sExploreTable, sPatrolTable;
    static Virtuals sClassTable, sPriestTable;
    void (EEActiveGroup::*start)();
    float ***shares;
    S32 i;

    t.Function(start);
    sTest = &t;
    sGroupTable.Copy("EEActiveGroup::vftable", 12);
    WatchGoal(sGatherTable, "EEUGGather::vftable");
    WatchGoal(sGroundTable, "EEUGAttackGround::vftable");
    WatchGoal(sAttackTable, "EEUGAttackUnit::vftable");
    WatchGoal(sHealTable, "EEUGHealUnit::vftable");
    WatchGoal(sExploreTable, "EEUGExplore::vftable");
    WatchGoal(sPatrolTable, "EEUGPatrol::vftable");
    sHealTable.Set(28, Watch("can heal", "u:b"));
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sPriestTable.Copy("EEUCBasicPriest::vftable", 60);
    sClassTable.Set(29, Watch("enters", "u:v"));
    sPriestTable.Set(29, Watch("enters", "u:v"));
    sGiven = (EEUGExplore *)sCopy;
    t.Find("DAT_008d200c", shares);
    *shares = sShareRows;
    Watch(t, "EEComplexUnit::FUN_005f05bd", "@pbi:v");
    Watch(t, "EEComplexUnit::FUN_004412d4", "@pi:v");
    Watch(t, "EEComplexUnit::FUN_005e9664", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005eae25", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005f007a", "@u:v");
    Watch(t, "EEComplexUnit::FUN_005e911a", "@ui:b");
    Watch(t, "EEUnit::FUN_0061680d", "@uTp:f");
    Watch(t, "EEGoalQueueContainer::FUN_005f5b43", "i:v");
    Watch(t, "EEUGGather::FUN_0061135d", "u:v");
    Watch(t, "EEUnitClass::FUN_00622017", "i:r");
    Watch(t, "EEAIContinentManager::FUN_004256be", "uii:b");
    Watch(t, "EEActiveGroup::FUN_005db641", ":v");
    Watch(t, "EEActiveGroup::FUN_005dd2aa", ":v");
    Watch(t, "FUN_004b12a2", "_puiii:v");
    Watch(t, "??0EEUGLocation@@QAE@ABVGE2DPoint@@_N11M1E@Z", "xbbbfbb:h");
    Watch(t, "??0EEUGLocation@@QAE@ABVGE3DPoint@@_N11M1E@Z", "lbbbfbb:h");
    Watch(0x600381, "can convert", "uuB:b");
    while (t.Case(40000)) {
        EEActiveGroup *group = sGroup;
        MakeWorld(t);
        sGroup.Clear();
        sGather.Clear();
        sGround.Clear();
        sAttack.Clear();
        sHeal.Clear();
        sExplore.Clear();
        sCopy.Clear();
        sPatrol.Clear();
        sFlags.Clear();
        sGroupTable.Give(group);
        sGatherTable.Give((EEUGGather *)sGather);
        sGroundTable.Give((EEUGAttackGround *)sGround);
        sAttackTable.Give((EEUGAttackUnit *)sAttack);
        sHealTable.Give((EEUGHealUnit *)sHeal);
        sExploreTable.Give((EEUGExplore *)sExplore);
        sExploreTable.Give((EEUGExplore *)sCopy);
        sPatrolTable.Give((EEUGPatrol *)sPatrol);
        for (i = 0; i < 18; i++) {
            sShareRows[i] = sShares[i];
            sShares[i][0] = t.OneIn(2) ? 0.0f : 0.5f;
            sShares[i][1] = t.OneIn(2) ? 0.0f : 0.5f;
        }
        for (i = 0; i < kThings; i++) {
            static const S32 sTypes[] = { kClassAirplane, kClassLandPriest, 6 };
            EEComplexUnit *unit = sThings[i];
            EEUnitClass *unitClass = sClasses[i];
            unitClass->mClassType = sTypes[t.Random(0, 2)];
            unitClass->mIndex = t.OneIn(5) ? kAirport : 7;
            unitClass->mField_224 = t.Random(14, 15);
            unitClass->mField_3af = !t.OneIn(4);
            unitClass->mUnknown623 = t.OneIn(2);
            unitClass->mFamily = t.OneIn(5) ? 17 : t.Random(0, 1);
            unitClass->mAmmoType = t.Random(0, 1);
            if (unitClass->mClassType == kClassLandPriest)
                sPriestTable.Give(unitClass);
            else
                sClassTable.Give(unitClass);
            sUpgrades[i]->mSpeed = t.OneIn(2) ? 0.0f : 1.0f;
            sUpgrades[i]->mAttack = t.OneIn(4) ? 0.0f : 1.0f;
            unit->mUnknown335 = !t.OneIn(4);
            unit->mUnknown341 = t.OneIn(2);
            unit->mUnknown1d8 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[0];
            unit->mVelocity = t.OneIn(2) ? 0.0f : 1.0f;
            const_cast<GETransformation &>(unit->GetLocation()).SetPosition(
                t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), (float)t.Random(0, 1));
            unit->mTile->mHeight = (float)t.Random(0, 1);
            unit->mTileX = t.Random(-1, kSize);
            unit->mTileY = t.Random(-1, kSize);
            unit->mResource = t.Random(2, 4);
            sCurrent[i].Clear();
            if (t.OneIn(2))
                sGatherTable.Give((EEUGGather *)sCurrent[i]);
            else
                sGroundTable.Give((EEUGGather *)sCurrent[i]);
            sCurrent[i]->mResourceTarget = t.OneIn(4) ? NULL : (EEUnit *)(EEComplexUnit *)sThings[t.Random(0, 2)];
            unit->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)(EEUGGather *)sCurrent[i];
            memset(sQueues[i], 0, sizeof(sQueues[i]));
            for (S32 j = 0; j < 4; j++)
                if (t.OneIn(2))
                    ((EEGoalQueueContainer *)((char *)sQueues[i] + j * kQueueSize))->mGoals.push_back((EEUGExplore *)sCopy);
            ((U32 *)&unit->mGoalQueues)[1] = (U32)sQueues[i];
            ((U32 *)&unit->mGoalQueues)[2] = (U32)(sQueues[i] + sizeof(sQueues[i]) / 4);
            ((U32 *)&unit->mGoalQueues)[3] = (U32)(sQueues[i] + sizeof(sQueues[i]) / 4);
        }
        // the target of each kind of order: always there, as the original wants it
        sGather->mStorageTarget = sThings[t.Random(0, kThings - 1)];
        sGather->mResourceTarget = sThings[t.Random(0, 2)];
        sAttack->mTargetUnit = sThings[t.Random(0, kThings - 1)];
        sAttack->mAttackingUnit = sThings[0];
        sHeal->mHealee = sThings[t.Random(0, kThings - 1)];
        sPatrol->mPatrolGroup = sFlags;
        sPatrol->mCurrentPatrolPoint = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
        sFlags->mPoints.push_back(sThings[1]);
        sFlags->mPoints.push_back(sThings[2]);
        for (i = t.Random(0, 3); i > 0; i--)
            group->mUnits.push_back(sThings[t.Random(0, kThings - 1)]);
        group->mPlayer = sPlayers[t.Random(0, 2)];
        group->mUnknownb5 = t.OneIn(2);
        group->mUnknown6c = sOrders[t.Random(0, sizeof(sOrders) / sizeof(sOrders[0]) - 1)];
        switch (group->mUnknown6c) {
        case kStateDropoffResource:
        case kStateGatherResource:
            group->mGoal = (EEUGGather *)sGather;
            break;
        case kStateAttackLocation:
            group->mGoal = (EEUGAttackGround *)sGround;
            break;
        case kStateAttackEnemyUnit:
            group->mGoal = (EEUGAttackUnit *)sAttack;
            break;
        case kStateHealUnit:
            group->mGoal = (EEUGHealUnit *)sHeal;
            break;
        case kStateFindUnexploredArea:
            group->mGoal = (EEUGExplore *)sExplore;
            break;
        case kStateMoveToNextPatrolPoint:
            group->mGoal = (EEUGPatrol *)sPatrol;
            break;
        }
        (group->*start)();
        t.Put(group->mUnknownb6);
        t.Put(sAttack->mAttackingUnit == NULL);
        t.Put(&sCopy->mTileLocation, 8);
        group->mUnits.clear();
        sFlags->mPoints.clear();
        for (i = 0; i < kThings; i++)
            for (S32 j = 0; j < 4; j++)
                ((EEGoalQueueContainer *)((char *)sQueues[i] + j * kQueueSize))->mGoals.clear();
    }
}

static Made<EEAreaEffect> sEffects[4];
static Virtuals sEffectTable;

static double __fastcall AnyFraction(RTSPhysics *, int, float least, float most)
{
    sTest->Put(least);
    sTest->Put(most);
    return sTest->RandomFloat(least, most);
}

static void AddEffects(Test &t, EEUnitAreaEffectList &effects)
{
    for (S32 i = t.Random(0, 3); i > 0; i--)
        effects.mItems.push_back(sEffects[t.Random(0, 3)]);
}

static void MakeEffects()
{
    for (S32 i = 0; i < 4; i++) {
        sEffects[i].Clear();
        sEffectTable.Give((EEAreaEffect *)sEffects[i]);
    }
}

DIFFTEST(UnitChecksum, "EEComplexUnit::FUN_00616808")
{
    static Virtuals sGoalTable;
    static Made<EEUnitAction> sAction;
    S32 (EEComplexUnit::*sum)(U32);
    t.Function(sum);
    sTest = &t;
    sEffectTable.Copy("EEAreaEffect::vftable", 19);
    sEffectTable.Set(5, Watch("effect", ":r"));
    sGoalTable.Copy("EEUGGather::vftable", 40);
    sGoalTable.Set(6, Watch("goal", ":r"));
    while (t.Case(20000)) {
        S32 j;
        MakeWorld(t);
        MakeEffects();
        EEComplexUnit *unit = sThings[0];
        unit->mComplexUnit = sThings[t.Random(0, 1)];
        EEComplexUnit *complex = unit->mComplexUnit;
        unit->mTileX = t.Random();
        unit->mTileY = t.Random();
        unit->mHitPoints = t.Random();
        sAction->mState = t.Random();
        complex->mAction = t.OneIn(3) ? NULL : (EEUnitAction *)sAction;
        complex->mTimesUpdated = t.Random();
        complex->mActiveGroup = t.OneIn(2) ? NULL : (EEActiveGroup *)sGroup;
        complex->mCruiseAltitude = t.RandomFloat(-9.0f, 9.0f);
        const_cast<GETransformation &>(complex->GetLocation()).SetPosition(
            t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
        sGoalTable.Give((EEUGGather *)sGather);
        memset(sQueues[0], 0, sizeof(sQueues[0]));
        S32 queues = t.Random(0, 4);
        // none longer than the one before: the library's operator= of the
        // original, not the function, uses the heap in another way then
        S32 most = 3;
        for (j = 0; j < 4; j++)
            for (S32 i = most = t.Random(0, most); i > 0; i--)
                ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))->mGoals.push_back((EEUGGather *)sGather);
        ((U32 *)&complex->mGoalQueues)[1] = (U32)sQueues[0];
        ((U32 *)&complex->mGoalQueues)[2] = (U32)((char *)sQueues[0] + queues * kQueueSize);
        ((U32 *)&complex->mGoalQueues)[3] = (U32)((char *)sQueues[0] + queues * kQueueSize);
        AddEffects(t, unit->mUnknownf8);
        AddEffects(t, unit->mUnknowne4);
        t.Put((unit->*sum)(t.Random()));
        unit->mUnknownf8.mItems.clear();
        unit->mUnknowne4.mItems.clear();
        for (j = 0; j < 4; j++)
            ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))->mGoals.clear();
    }
}

DIFFTEST(UnitEffectsReach, "EEComplexUnit::FUN_005ec018")
{
    void (EEComplexUnit::*reach)();
    t.Function(reach);
    sTest = &t;
    sEffectTable.Copy("EEAreaEffect::vftable", 19);
    sEffectTable.Set(7, Watch("reaches", ":f"));
    Watch(t, "EEAEManager::FUN_006637b3", "fxipu:v");
    while (t.Case(10000)) {
        MakeWorld(t);
        MakeEffects();
        EEComplexUnit *unit = sThings[0];
        const_cast<GETransformation &>(unit->GetLocation()).SetPosition(
            t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f));
        AddEffects(t, unit->mUnknowne4);
        (unit->*reach)();
        unit->mUnknowne4.mItems.clear();
    }
}

static bool __fastcall Suits(void *, int, const GE3DPoint &place)
{
    sTest->Put(&place, 8);                                      // its height is never set
    return sTest->OneIn(4);
}

DIFFTEST(UnitPlaceNear, "EEComplexUnit::FUN_005ec141")
{
    static Virtuals sUnitTable;
    bool (EEComplexUnit::*find)(const GE3DPoint &, GE3DPoint &, S32, float, float, float, float, EEFleeFromLocationScreenBase &);
    void *table[2] = { NULL, (void *)Suits };
    void **place = table;
    t.Function(find);
    sTest = &t;
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sUnitTable.Set(23, Watch("middle", "L:v"));
    Replace(t, "RTSPhysics::FUN_005531a8", (void *)AnyFraction);
    Watch(t, "FUN_0062d528", "_ll:f");
    Watch(t, "FUN_00637b76", "_fff:f");
    while (t.Case(20000)) {
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        sUnitTable.Give(unit);
        GE3DPoint from(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
        GE3DPoint location(0.0f, 0.0f, 0.0f);
        t.Put((unit->*find)(from, location, t.Random(0, 6), t.RandomFloat(-3.0f, 0.0f), t.RandomFloat(0.0f, 3.0f),
                            t.RandomFloat(0.0f, 4.0f), t.RandomFloat(4.0f, 9.0f), *(EEFleeFromLocationScreenBase *)&place));
        t.Put(&location, 8);
    }
}

DIFFTEST(UnitForgetsOrders, "EEComplexUnit::FUN_005e9664")
{
    static Virtuals sGoalTable;
    static Made<EEAirTrafficControl> sControls[2];
    void (EEComplexUnit::*empty)(U32);
    t.Function(empty);
    sTest = &t;
    sGoalTable.Copy("EEUGGather::vftable", 40);
    sGoalTable.Set(19, Watch("leaves", "u:v"));
    Watch(t, "EEGoalQueueContainer::FUN_005f5ac9", ":v");
    Watch(t, "EEComplexUnit::FUN_005f007a", "@u:v");
    Watch(t, "EEComplexUnit::FUN_005efc7c", "@:r");
    Watch(t, "EEComplexUnit::FUN_005efc8e", "@:v");
    Watch(t, "EEAirTrafficControl::FUN_00542bc2", "ui:v");
    while (t.Case(10000)) {
        static const S32 sIndices[] = { kUnitAirport, kEnterpriseCarrier, kNexusCarrier, 7 };
        S32 j;
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        if (t.OneIn(5))
            unit->mClass = NULL;
        sClasses[0]->mIndex = sIndices[t.Random(0, 3)];
        sClasses[0]->mField_344 = t.Random(0, 2);
        for (j = 0; j < 3; j++) {
            sPlayers[j]->mAirTrafficControls[0] = sControls[0];
            sPlayers[j]->mAirTrafficControls[1] = sControls[1];
        }
        sGoalTable.Give((EEUGGather *)sGather);
        memset(sQueues[0], 0, sizeof(sQueues[0]));
        for (j = 0; j < 4; j++)
            for (S32 i = t.Random(0, 3); i > 0; i--)
                ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))->mGoals.push_back((EEUGGather *)sGather);
        ((U32 *)&unit->mGoalQueues)[1] = (U32)sQueues[0];
        ((U32 *)&unit->mGoalQueues)[2] = (U32)((char *)sQueues[0] + sizeof(sQueues[0]));
        ((U32 *)&unit->mGoalQueues)[3] = (U32)((char *)sQueues[0] + sizeof(sQueues[0]));
        (unit->*empty)(t.Random(0, 3));
        for (j = 0; j < 4; j++)
            ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))->mGoals.clear();
    }
}

static EETechTreeNode *__fastcall NodeOf(EETechTree *, int, S32 technology)
{
    static Made<EETechTreeNode> sNode;
    static Virtuals sNodeTable;
    static bool sIsMade;
    if (!sIsMade) {
        sNodeTable.Copy("EETechTreeNode::vftable", 10);
        sNodeTable.Set(3, Watch("costs", "iif:r"));
        sIsMade = true;
    }
    sNodeTable.Give((EETechTreeNode *)sNode);
    sTest->Put(technology);
    return sTest->OneIn(5) ? NULL : (EETechTreeNode *)sNode;
}

DIFFTEST(PlayerGetsCostBack, "EEPlayer::FUN_0055473f")
{
    static Virtuals sPlayerTable;
    static Made<EEUCUpgradeTable> sCosts;
    void (EEPlayer::*giveBack)(EEUnitClass *, S32, float);
    EEUnitClass **classes;
    t.Function(giveBack);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sTest = &t;
    sPlayerTable.Copy("EEPlayer::vftable", 50);
    sPlayerTable.Set(18, Watch("gets", "ii:v"));
    sPlayerTable.Set(27, Watch("pays", "i:r"));
    Replace(t, "EETechTree::FUN_004019a1", (void *)NodeOf);
    Watch(t, "EEPlayer::FUN_00556b41", "ii:r");
    while (t.Case(10000)) {
        MakeWorld(t);
        EEPlayer *player = sPlayers[1];
        sPlayerTable.Give(player);
        S32 index = t.Random(0, 5);
        sClasses[0]->mIndex = index;
        sClasses[0]->mTech = t.OneIn(5) ? kNoTechnology : t.Random(1, 20000);
        for (S32 i = 0; i < kUpgradeCount; i++)
            sCosts->mUpgrades[i].mCost = t.RandomFloat(0.0f, 20.0f);
        sClasses[0]->mUpgrade = t.OneIn(5) ? NULL : (EEUCUpgradeTable *)sCosts;
        classes[index] = t.OneIn(6) ? NULL : (EEUnitClass *)sClasses[0];
        (player->*giveBack)(sClasses[0], t.Random(0, kUpgradeCount - 1), t.RandomFloat(0.0f, 1.0f));
        classes[index] = NULL;
    }
}

static EEUnit *__fastcall UnitOf(RTSWorld *, int, U32 id)
{
    sTest->Put(id);
    return id < kThings ? (EEUnit *)(EEComplexUnit *)sThings[id] : NULL;
}

DIFFTEST(PlayerSelects, "EEPlayer::FUN_0055480e")
{
    static U32 sSelection[64];
    static Virtuals sSelectionTable;
    void (EEPlayer::*select)(U32, bool);
    t.Function(select);
    sTest = &t;
    sSelectionTable.Copy("EESelectedGroup::vftable", 12);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitOf);
    Watch(t, "EEPlayer::FUN_0055b2e2", "ibb:v");
    while (t.Case(10000)) {
        MakeWorld(t);
        EEPlayer *player = sPlayers[1];
        EEGroup *selection = (EEGroup *)sSelection;
        memset(sSelection, 0, sizeof(sSelection));
        sSelectionTable.Give(selection);
        for (S32 i = t.Random(0, 2); i > 0; i--)
            selection->mUnits.push_back(sThings[t.Random(0, kThings - 1)]);
        player->mSelection = (EESelectedGroup *)selection;
        (player->*select)(t.Random(0, kThings), t.OneIn(2));
        selection->mUnits.clear();
    }
}

// A building's tick, which makes units (00624df8). sThings[0] is the building,
// sThings[1] what it makes.
static const unsigned char sGoalKinds[] = { kGoalLocation, kGoalAttackUnit, kGoalBuildRepair, kGoalLoadGarrison };
const S32 kGoalKinds = 4;
const S32 kMadeClass = 3;                                       // its row

static Made<EEUGLoadGarrison> sGoals[kGoalKinds];               // the largest of them
static Made<EEUGLoadGarrison> sGoalCopies[kGoalKinds];
static Virtuals sGoalTables[kGoalKinds];
static Virtuals sNewLocation;
static Virtuals sNewGather;
static Made<TechData_005bd8cf> sTechnology;

static void *__fastcall CopyGoal(EEUnitGoal *goal)
{
    S32 i;
    for (i = 0; i < kGoalKinds - 1 && sGoalKinds[i] != goal->mKind; i++)
        ;
    sTest->Put("copy");
    sTest->Put(i);
    return (EEUGLoadGarrison *)sGoalCopies[i];
}

static void WatchAllOfGoal(Virtuals &virtuals)
{
    virtuals.Set(0, Watch("delete goal", "i:v"));
    virtuals.Set(1, Watch("one more", "u:v"));
    virtuals.Set(4, (void *)CopyGoal);
    virtuals.Set(9, Watch("shared", ":b"));
    virtuals.Set(10, Watch("where", "L:v"));
    virtuals.Set(12, Watch("starts with", ":r"));
    virtuals.Set(28, Watch("can", "u:b"));
}

static void *__fastcall NewLocation(EEUGLocation *goal, int, const GE3DPoint &location, bool a, bool b, bool c, float yaw,
                                    bool d, unsigned char e)
{
    sTest->Put("new location");
    sTest->Put(&location, sizeof(location));
    sTest->Put(a);
    sTest->Put(b);
    sTest->Put(c);
    sTest->Put(yaw);
    sTest->Put(d);
    sTest->Put((U32)e);
    memset(goal, 0, sizeof(EEUGLocation));
    sNewLocation.Give(goal);
    goal->mKind = kGoalLocation;
    return goal;
}

static void *__fastcall NewGather(EEUGGather *goal, int, EEUnit *resource, EEComplexUnit *storage, bool a)
{
    sTest->Put("new gather");
    PutThing(*sTest, resource);
    PutThing(*sTest, storage);
    sTest->Put(a);
    memset(goal, 0, sizeof(EEUGGather));
    sNewGather.Give(goal);
    goal->mKind = kGoalGather;
    return goal;
}

static EETechTreeNode *__fastcall NodeOfMade(EETechTree *, int, S32 technology)
{
    static Made<EETechTreeNode> sNode;
    sTest->Put(technology);
    sNode->mData = sTechnology;
    return sNode;
}

static void TurnTo(GETransformation &place)
{
    place.MakeIdentity();
    place.SetPosition(sTest->RandomFloat(0.0f, 9.0f), sTest->RandomFloat(0.0f, 9.0f), 0.0f);
    place.SetOrientationYPR(sTest->RandomFloat(-3.0f, 3.0f), 0.0f, 0.0f);
}

static bool __cdecl PlaceOnLand(const GE3DPoint &to, EEUnitClass *unitClass, S32 x, S32 y, S32 size, S32 distance, bool a,
                                bool hasGoal, bool b, GETransformation &place, EEUnit *building)
{
    sTest->Put("on land");
    if (hasGoal)
        sTest->Put(&to, sizeof(to));
    sTest->Put(unitClass == (EEUnitClass *)sClasses[1]);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    sTest->Put(distance);
    sTest->Put(a);
    sTest->Put(hasGoal);
    sTest->Put(b);
    PutThing(*sTest, building);
    TurnTo(place);
    return !sTest->OneIn(4);
}

static bool __cdecl PlaceOnWater(const GE3DPoint &to, EEUnitClass *unitClass, EEUnit *building, bool hasGoal,
                                 GETransformation &place)
{
    sTest->Put("on water");
    if (hasGoal)
        sTest->Put(&to, sizeof(to));
    sTest->Put(unitClass == (EEUnitClass *)sClasses[1]);
    PutThing(*sTest, building);
    sTest->Put(hasGoal);
    TurnTo(place);
    return !sTest->OneIn(4);
}

static EEUnit *__fastcall MakeOne(EEUnitClass *unitClass, int, const GETransformation &place, U32 player, bool a, EEUnit *after)
{
    sTest->Put("make");
    sTest->Put(unitClass == (EEUnitClass *)sClasses[1]);
    sTest->Put(place.GetX());
    sTest->Put(place.GetY());
    sTest->Put(player);
    sTest->Put(a);
    PutThing(*sTest, after);
    return (EEComplexUnit *)sThings[1];
}

static void __cdecl TilesBetween(S32 x, S32 y, S32 toX, S32 toY, std::vector<U2DPoint<S32> > &tiles, bool a, bool b)
{
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(toX);
    sTest->Put(toY);
    sTest->Put(tiles.size());
    sTest->Put(a);
    sTest->Put(b);
    for (S32 i = sTest->Random(0, 3); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(sTest->Random(0, 8), sTest->Random(0, 8)));
}

static bool __cdecl PlaceNear(const GE3DPoint &from, EEUnit *unit, EEUnitClass *unitClass, S32 x, S32 y, S32 size,
                              S32 distance, bool a, bool b, bool c, bool d, GETransformation &place, EEUnit *other)
{
    sTest->Put(&from, sizeof(from));
    PutThing(*sTest, unit);
    sTest->Put(unitClass == NULL);
    sTest->Put(x);
    sTest->Put(y);
    sTest->Put(size);
    sTest->Put(distance);
    sTest->Put(a);
    sTest->Put(b);
    sTest->Put(c);
    sTest->Put(d);
    PutThing(*sTest, other);
    TurnTo(place);
    return sTest->OneIn(2);
}

DIFFTEST(BuildingTick, "EEUnitClass::FUN_00624df8")
{
    static const S32 sTypes[] = { kClassAirplane, kClassLandCitizen, kClassNavalCitizen, 6 };
    static const S32 sIndices[] = { kAirport, kEnterpriseCarrier, kNexusCarrier, 65, 7 };
    static const char *sTables[] = { "EEUGLocation::vftable", "EEUGAttackUnit::vftable", "EEUGBuildRepair::vftable",
                                     "EEUGLoadGarrison::vftable" };
    static Virtuals sUnitTable, sClassTable, sPlayerTable, sTreeTable;
    static Made<EETechTree> sTree;
    static Made<EEAirTrafficControl> sControls[2];
    static Made<EEUnitAction> sAction;
    static Made<EEUGLoadGarrison> sOther;
    static EEUnitBehavior *sBehaviors[16];
    void (EEUnitClass::*tick)(EEComplexUnit *);
    EEUnitClass **classes;
    U32 *behaviors;
    S32 i;

    t.Function(tick);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    t.Find("EEUnitBehavior::DAT_008d2040", behaviors);
    behaviors[1] = (U32)sBehaviors;
    behaviors[2] = behaviors[3] = (U32)(sBehaviors + 16);
    for (i = 0; i < 16; i++)
        sBehaviors[i] = (EEUnitBehavior *)(0x1000 + i);
    sTest = &t;
    for (i = 0; i < kGoalKinds; i++) {
        sGoalTables[i].Copy(sTables[i], 40);
        WatchAllOfGoal(sGoalTables[i]);
    }
    sNewLocation.Copy("EEUGLocation::vftable", 40);
    WatchAllOfGoal(sNewLocation);
    sNewGather.Copy("EEUGGather::vftable", 40);
    WatchAllOfGoal(sNewGather);
    sUnitTable.Copy("EEComplexUnit::vftable", 60);
    sUnitTable.Set(23, Watch("middle", "L:v"));
    sClassTable.Copy("EEUnitClass::vftable", 60);
    sClassTable.Set(13, (void *)MakeOne);
    sClassTable.Set(21, Watch("isn't made here", ":b"));
    sClassTable.Set(23, Watch("turns", ":b"));
    sClassTable.Set(27, Watch("places", ":r"));
    sClassTable.Set(29, Watch("enters", "u:v"));
    sClassTable.Set(46, Watch("each tick", "u:v"));
    sPlayerTable.Copy("EEPlayer::vftable", 50);
    sPlayerTable.Set(29, Watch("is a person", ":b"));
    sPlayerTable.Set(30, Watch("more", "i:r"));
    sPlayerTable.Set(31, Watch("most", "i:r"));
    sTreeTable.Fill(Watch("researched", "i:v"));
    Replace(t, "EETechTree::FUN_004019a1", (void *)NodeOfMade);
    Replace(t, "FUN_0062e1cf", (void *)PlaceOnLand);
    Replace(t, "FUN_0062d91e", (void *)PlaceOnWater);
    Replace(t, "FUN_0062e201", (void *)PlaceNear);
    Replace(t, "FUN_0063379d", (void *)TilesBetween);
    Replace(t, "??0EEUGLocation@@QAE@ABVGE3DPoint@@_N11M1E@Z", (void *)NewLocation);
    Replace(t, "??0EEUGGather@@QAE@PAVEEUnit@@PAVEEComplexUnit@@_N@Z", (void *)NewGather);
    Watch(t, "FUN_0062c7c8", "_tu:b");
    Watch(t, "EEPlayer::FUN_00556e11", "bb:r");
    Watch(t, "EEUnit::FUN_00616255", "@uiibb:b");
    Watch(t, "EEComplexUnit::FUN_004412d4", "@pi:v");
    Watch(t, "EEComplexUnit::FUN_005e8715", "@ub:r");
    Watch(t, "EEComplexUnit::FUN_005e8b19", "@u:v");
    Watch(t, "EEComplexUnit::FUN_005e9664", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005efcf0", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005f043b", "@mb:v");
    Watch(t, "EEComplexUnit::FUN_005f077c", "@i:v");
    Watch(t, "EEComplexUnit::FUN_005fe930", "@:v");
    Watch(t, "EEComplexUnit::FUN_006055bb", "@:v");
    Watch(t, "EEUGLoadContainer::FUN_0061321d", "u:v");
    Watch(t, "EEUnitClass::FUN_00625842", "u:v");
    Watch(t, "EEUnitClass::FUN_00625a31", "u:v");
    while (t.Case(60000)) {
        S32 j;
        MakeWorld(t);
        EEComplexUnit *unit = sThings[0];
        for (i = 0; i < kThings; i++) {
            sUnitTable.Give((EEComplexUnit *)sThings[i]);
            sClassTable.Give((EEUnitClass *)sClasses[i]);
            sThings[i]->mComplexUnit = sThings[i];
            GETransformation &location = const_cast<GETransformation &>(sThings[i]->GetLocation());
            location.MakeIdentity();
            location.SetPosition(t.RandomFloat(0.0f, 9.0f), t.RandomFloat(0.0f, 9.0f), 0.0f);
            sThings[i]->mTileX = t.Random(0, 8);
            sThings[i]->mTileY = t.Random(0, 8);
        }
        for (i = 0; i < 3; i++) {
            sPlayerTable.Give((EEPlayer *)sPlayers[i]);
            sPlayers[i]->mTechTree = sTree;
            sPlayers[i]->mUnknownb41 = t.OneIn(3);
            sPlayers[i]->mAirTrafficControls[0] = sControls[0];
            sPlayers[i]->mAirTrafficControls[1] = sControls[1];
        }
        *(U32 *)(EETechTree *)sTree = 0;
        sTreeTable.Give((EETechTree *)sTree);
        for (i = 0; i < 2; i++) {
            sControls[i]->mUnknown18 = t.Random(0, 3);
            sControls[i]->mUnknown1c = t.Random(0, 3);
        }
        sPhysics->mTickMilliseconds = t.Random(0, 3);
        EEWorld::DAT_00918300.mUnknownba0 = t.OneIn(8);
        sTechnology->mMakesObject = !t.OneIn(4);
        sTechnology->mObject = kMadeClass;
        classes[kMadeClass] = sClasses[1];
        sClasses[0]->mIndex = sIndices[t.Random(0, 4)];
        sClasses[1]->mClassType = sTypes[t.Random(0, 3)];
        sClasses[1]->mFamily = t.Random(15, 16);
        sClasses[1]->mTerrain = (unsigned char)t.Random(0, 15);
        sClasses[1]->mField_1ac = t.Random(0, 2);
        sClasses[1]->mField_344 = t.Random(1, 2);
        sClasses[1]->mField_381 = t.OneIn(2);
        sClasses[1]->mOuterCollisionSphere = t.RandomFloat(0.1f, 2.0f);
        unit->mHitPoints = t.OneIn(8) ? 0 : 1;
        unit->mUnknown27c = t.Random(0, 4);
        unit->mUnknown25c = t.Random(0, 99);
        sAction->mState = t.OneIn(2) ? 6002 : 1;
        unit->mAction = sAction;
        unit->mRottingAwayTime = t.Random(0, 4);
        unit->mUnknown1d0 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[2];
        sThings[2]->mUnknown1d0 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[3];
        sThings[3]->mUnknown1d0 = NULL;
        sThings[1]->mCurrentGoal = t.OneIn(3) ? NULL : (EEUnitGoal *)(EEUGLoadGarrison *)sGoals[0];
        for (i = 0; i < kGoalKinds; i++)
            for (j = 0; j < 2; j++) {
                EEUGLoadGarrison *goal = j == 0 ? sGoals[i] : sGoalCopies[i];
                memset((void *)goal, 0, sizeof(EEUGLoadGarrison));
                sGoalTables[i].Give(goal);
                goal->mKind = sGoalKinds[i];
            }
        EEUnit *target = t.OneIn(4) ? NULL : (EEUnit *)(EEComplexUnit *)sThings[4];
        ((EEUGAttackUnit *)(EEUnitGoal *)(EEUGLoadGarrison *)sGoals[1])->mTargetUnit = target;
        ((EEUGAttackUnit *)(EEUnitGoal *)(EEUGLoadGarrison *)sGoalCopies[1])->mTargetUnit = sThings[4];
        ((EEUGBuildRepair *)(EEUnitGoal *)(EEUGLoadGarrison *)sGoals[2])->mTargetUnit = sThings[5];
        memset((void *)(EEUGLoadGarrison *)sOther, 0, sizeof(EEUGLoadGarrison));
        sGoalTables[3].Give((EEUGLoadGarrison *)sOther);
        sGoals[3]->mContainer = !sClasses[1]->mField_381 && t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[5];
        sThings[5]->mUnknown1ec = t.OneIn(2) ? NULL : (EEUnitGoal *)(EEUGLoadGarrison *)sOther;
        memset(sQueues[0], 0, sizeof(sQueues[0]));
        for (j = 0; j < 4; j++)
            for (i = t.Random(0, 3); i > 0; i--)
                ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))
                    ->mGoals.push_back((EEUGLoadGarrison *)sGoals[t.Random(0, kGoalKinds - 1)]);
        ((U32 *)&unit->mGoalQueues)[1] = (U32)sQueues[0];
        ((U32 *)&unit->mGoalQueues)[2] = (U32)((char *)sQueues[0] + sizeof(sQueues[0]));
        ((U32 *)&unit->mGoalQueues)[3] = (U32)((char *)sQueues[0] + sizeof(sQueues[0]));
        (sClasses[0].operator->()->*tick)(unit);
        t.Put(unit->mUnknown27c);
        for (i = 0; i < kThings; i++) {
            t.Put(sThings[i]->mRottingAwayTime);
            t.Put((U32)sThings[i]->mBehavior);
        }
        t.Put(&((EEUGLocation *)(EEUnitGoal *)(EEUGLoadGarrison *)sGoalCopies[0])->mLocation, 8);
        for (j = 0; j < 4; j++)
            ((EEGoalQueueContainer *)((char *)sQueues[0] + j * kQueueSize))->mGoals.clear();
        classes[kMadeClass] = NULL;
    }
}
