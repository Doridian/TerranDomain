// The computer player's unit manager: what it does with its buildings and what
// it is to train. The rest of the game is replaced on both sides, and says what
// it was asked.
#include "SmallWorld.h"

#include "../../src/ee/EECPBuildManager.h"
#include "../../src/ee/EECPCivilizationManager.h"
#include "../../src/ee/EECPCombatManager.h"
#include "../../src/ee/EECPPersonnel.h"
#include "../../src/ee/EECPResourceManager.h"
#include "../../src/ee/EECPUMGatherUnitsScreenBase.h"
#include "../../src/ee/EECPUnitManager.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/EEUGGather.h"
#include "../../src/ee/UnitClassRows.h"
#include "Replace.h"

typedef std::deque<EEComplexUnit *> Units;
typedef std::deque<QueuedUnits_0049014f> Queued;

const S32 kBoat = 109;
const S32 kUnitCount = 14;

// the classes that there are, their technologies' epochs, and where each is made
static const struct Kind {
    S32 mIndex;
    S32 mType;
    S32 mEpoch;
    S32 mMadeAt[2];
} sKinds[] = {
    { kCitizen, 6, 0, { kTownCenter, kCapitol } },
    { kFemaleCitizen, 6, 0, { kTownCenter, kCapitol } },
    { kBoat, 22, 1, { kDock, kNavalYard } },
    { kTransportBronze, 18, 1, { kDock, kNavalYard } },
    { 5, 5, 0, { kBarracks, kArcheryRange } },
    { 9, 5, 2, { kStable, kBarracks } },
    { kBarracks, 2, 0, { kCitizen, kFemaleCitizen } },
    { kArcheryRange, 2, 1, { kCitizen, kFemaleCitizen } },
    { kStable, 2, 1, { kCitizen, kFemaleCitizen } },
    { kDock, 21, 0, { kCitizen, kFemaleCitizen } },
    { kNavalYard, 21, 2, { kCitizen, kFemaleCitizen } },
    { kTownCenter, 2, 0, { kSettlement, kSettlement } },
    { kFarm, 2, 0, { kCitizen, kFemaleCitizen } },
    { kGuardTower, 2, 1, { kCitizen, kFemaleCitizen } }
};
const S32 kKindCount = sizeof(sKinds) / sizeof(sKinds[0]);

static Test *sTest;
static Made<EECPCivilizationManager> sCivilization;
static Made<EEComputerPlayer> sComputer;
static Made<EECPBuildManager> sBuild;
static Made<EECPCombatManager> sCombat;
static Made<EEUnitClass> sKindClasses[kKindCount];
static Made<EETechTreeNode> sKindNodes[kKindCount];
static Made<TechData_005bd8cf> sKindData[kKindCount];
static Made<EEComplexUnit> sUnits[kUnitCount];
static Made<EETown> sTowns[3];
static Made<EEAIContinent> sContinents[3];
static Made<EETechTree> sTree;
static void *sClassFunctions[80];
static void *sNodeFunctions[8];
static void *sPlayerFunctions[80];
static S32 sLimit;
static S32 sPopulation;
static S32 sRiches;

static void No() {}

static S32 KindOf(S32 technology) { return technology % 1000; }
static bool __fastcall IsMadeHere(EEUnitClass *unitClass) { return unitClass->mIndex != kStable; }
static bool __fastcall IsBuilding(EEUnitClass *unitClass)
{
    return unitClass->mClassType == 2 || unitClass->mClassType == 21;
}
static S32 __fastcall Places(EEUnitClass *unitClass) { return 1 + unitClass->mIndex % 2; }
static bool __fastcall CanBeMade(EETechTreeNode *node) { return node->mUnknown06; }
static bool __fastcall IsObsolete(EETechTreeNode *node) { return node->mIsObsolete; }
static S32 __fastcall Limit(EEPlayer *, void *, S32) { return sLimit; }
static bool __fastcall CanPay(EEPlayer *, void *, EETechTreeNode *node, S32 unitClass, S32 count)
{
    sTest->Put(node->mData->mId);
    sTest->Put(unitClass);
    sTest->Put(count);
    return count <= sRiches;
}
static S32 __fastcall Population(EEPlayer *, void *, bool isAll, bool) { return isAll ? sPopulation : sPopulation / 2; }

static EETechTreeNode *__fastcall Technology(EETechTree *, void *, S32 id)
{
    if (id < 1000 || KindOf(id) >= kKindCount)
        return NULL;
    return sKindNodes[KindOf(id)];
}
static void Tell(S32 what, S32 first, S32 second)
{
    sTest->Put(what);
    sTest->Put(first);
    sTest->Put(second);
}
static S32 Number(void *unit) { return unit == NULL ? -1 : (S32)((Made<EEComplexUnit> *)unit - sUnits); }

static void __fastcall Queue(EEComplexUnit *unit, void *, S32 technology, bool isFirst)
{
    Tell(1, Number(unit), technology * 2 + isFirst);
    if (unit->mBuildingQueue.size() < 9)
        unit->mBuildingQueue.push_back(technology);
}
static EETown *__fastcall TownOf(EEComplexUnit *unit)
{
    S32 town = Number(unit) % 4;

    return town == 3 ? NULL : (EETown *)sTowns[town];
}
static U16 __fastcall AreaOf(EEAIContinentManager *, void *, EEUnit *unit) { return unit->mTileX / 5; }
static EEAIContinent *__fastcall ContinentOf(EEAIContinentManager *, void *, EEUnit *unit)
{
    S32 continent = unit->mTileX / 5;

    return continent == 3 ? NULL : (EEAIContinent *)sContinents[continent % 3];
}
static EEAIPathArea *__fastcall PathArea(EEAIContinentManager *, void *, const U2DPoint<S32> &tile)
{
    return (EEAIPathArea *)(tile.GetX() / 4 + 1);
}
static EEAIContinent *__fastcall ContinentAt(EEAIContinentManager *, void *, U32 x, U32)
{
    return sContinents[x % 3];
}
static void __fastcall Need(EECPResourceManager *, void *, EETechTreeNode *node, S32 count)
{
    Tell(2, node->mData->mId, count);
}
static void __fastcall Forgo(EECPResourceManager *, void *, EETechTreeNode *node, S32 count)
{
    Tell(3, node->mData->mId, count);
}
static void __fastcall Build(EECPBuildManager *, void *, U32 unitClass, bool isAgain, bool isFirst)
{
    Tell(4, unitClass, isAgain * 2 + isFirst);
}
static void __fastcall BuilderGone(EECPBuildManager *, void *, EEComplexUnit *unit) { Tell(5, Number(unit), 0); }
static void __fastcall NotTrained(EECPPersonnel *, void *, U32 unitClass, S32 count) { Tell(6, unitClass, count); }
static void __fastcall NextEpoch(EECPCivilizationManager *, void *, U32 time, bool isActual) { Tell(7, time, isActual); }
static S32 __fastcall Transport(EECPCivilizationManager *) { return kTransportBronze; }
static S32 __fastcall FishingBoat(EECPCivilizationManager *) { return kBoat; }
static S32 __fastcall GuardTower(EECPCivilizationManager *) { return kGuardTower; }

static void ReplaceBoth(Test &t, U32 address, const char *name, void *by)
{
    Replace(address, by);
    Replace(t, name, by);
}

static void ReplaceGame(Test &t)
{
    S32 i;

    sTest = &t;
    // the other side has been here
    for (i = 0; i < 3; i++)
        sContinents[i].Clear();
    for (i = 0; i < kKindCount; i++)
        sKindData[i].Clear();
    for (i = 0; i < kUnitCount; i++)
        sUnits[i].Clear();
    for (i = 0; i < 80; i++)
        sClassFunctions[i] = sPlayerFunctions[i] = No;
    sClassFunctions[0x48 / 4] = IsMadeHere;
    sClassFunctions[0x54 / 4] = IsBuilding;
    sClassFunctions[0x6c / 4] = Places;
    sPlayerFunctions[0x7c / 4] = Limit;
    sPlayerFunctions[0x80 / 4] = CanPay;
    sNodeFunctions[1] = CanBeMade;
    sNodeFunctions[2] = IsObsolete;
    ReplaceBoth(t, 0x4019a1, "EETechTree::FUN_004019a1", Technology);
    ReplaceBoth(t, 0x5e8908, "EEComplexUnit::FUN_005e8908", Queue);
    ReplaceBoth(t, 0x5ecb95, "EEComplexUnit::FUN_005ecb95", TownOf);
    ReplaceBoth(t, 0x41e111, "EEAIContinentManager::FUN_0041e111", AreaOf);
    ReplaceBoth(t, 0x42c49a, "EEAIContinentManager::FUN_0042c49a", ContinentOf);
    ReplaceBoth(t, 0x425f16, "EEAIContinentManager::FUN_00425f16", PathArea);
    ReplaceBoth(t, 0x41c537, "EEAIContinentManager::FUN_0041c537", ContinentAt);
    ReplaceBoth(t, 0x48b9e9, "EECPResourceManager::FUN_0048b9e9", Need);
    ReplaceBoth(t, 0x48d050, "EECPResourceManager::FUN_0048d050", Forgo);
    ReplaceBoth(t, 0x46802d, "EECPBuildManager::FUN_0046802d", Build);
    ReplaceBoth(t, 0x46569c, "EECPBuildManager::FUN_0046569c", BuilderGone);
    ReplaceBoth(t, 0x46de8c, "EECPCivilizationManager::SetNextEpochAdvanceTime", NextEpoch);
    ReplaceBoth(t, 0x46d0ef, "EECPCivilizationManager::FUN_0046d0ef", Transport);
    ReplaceBoth(t, 0x46d209, "EECPCivilizationManager::FUN_0046d209", FishingBoat);
    ReplaceBoth(t, 0x46d2b1, "EECPCivilizationManager::FUN_0046d2b1", GuardTower);
    ReplaceBoth(t, 0x556e11, "EEPlayer::FUN_00556e11", Population);
}

static S32 RandomKind(Test &t) { return t.Random(0, kKindCount - 1); }
static S32 TechnologyOf(S32 kind) { return (sKinds[kind].mEpoch + 1) * 1000 + kind; }

// the classes, the units and a manager that has them
static EECPUnitManager *MakeManager(Test &t)
{
    EEUnitClass **classes;
    S32 i;
    S32 j;

    MakeWorld(t);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sMap->mUnknown181730 = t.Random(0, 1);
    sMap->mLeftEdge = t.Random(0, 6);
    sMap->mRightEdge = 30;
    sMap->mPlayableHeight = 17;
    sTree.Clear();
    sTree->mCurrentEpoch = t.Random(0, 3);
    sTree->mEndEpoch = kEpochCount - 1;
    sComputer.Clear();
    *(void ***)(EEComputerPlayer *)sComputer = sPlayerFunctions;
    sComputer->mTechTree = sTree;
    sComputer->mCitizenShare = 0.45f;
    sComputer->mCivilization = sCivilization;
    sComputer->mCombatManager = sCombat;
    sBuild.Clear();
    sBuild->mStart.SetXY(kOffTheMap, kOffTheMap);
    if (!t.OneIn(3))
        sBuild->mStart.SetXY(t.Random(0, 14), t.Random(0, 14));
    sCivilization.Clear();
    sCivilization->mPlayer = sComputer;
    sCivilization->mBuild = sBuild;
    sLimit = t.Random(5, 60);
    sPopulation = t.Random(0, 40);
    sRiches = t.Random(0, 6);
    for (i = 0; i < 3; i++) {
        sTowns[i]->mNumber = i + 1;
        sContinents[i]->mNumber = i + 1;
        sContinents[i]->mShore.clear();
        for (j = t.Random(0, 4); j > 0; j--)
            sContinents[i]->mShore.push_back(U2DPoint<S32>(t.Random(0, 14), t.Random(0, 14)));
    }
    for (i = 0; i < kKindCount; i++) {
        const Kind &kind = sKinds[i];

        sKindClasses[i].Clear();
        *(void ***)(EEUnitClass *)sKindClasses[i] = sClassFunctions;
        sKindClasses[i]->mIndex = kind.mIndex;
        sKindClasses[i]->mClassType = kind.mType;
        sKindClasses[i]->mTech = TechnologyOf(i);
        sKindClasses[i]->mField_194 = t.Random(1, 3);
        for (j = 0; j < kKindCount; j++)
            if (sKinds[j].mMadeAt[0] == kind.mIndex || sKinds[j].mMadeAt[1] == kind.mIndex)
                sKindClasses[i]->mBuildTechs[sKindClasses[i]->mBuildTechCount++] = TechnologyOf(j);
        classes[kind.mIndex] = sKindClasses[i];
        sKindNodes[i].Clear();
        *(void ***)(EETechTreeNode *)sKindNodes[i] = sNodeFunctions;
        sKindNodes[i]->mData = sKindData[i];
        sKindNodes[i]->mUnknown06 = !t.OneIn(3);
        sKindNodes[i]->mIsObsolete = t.OneIn(5);
        sKindNodes[i]->mToEpoch = t.Random(0, 4);
        sKindData[i]->mId = TechnologyOf(i);
        sKindData[i]->mObject = t.OneIn(8) ? 0 : kind.mIndex;
        sKindData[i]->mMakesObject = sKindData[i]->mObject != 0 && !t.OneIn(6);
        for (j = 0; j < kCostCount; j++)
            sKindData[i]->mCosts[j] = t.Random(0, 3) * 10;
        sKindData[i]->mObjects.clear();
        for (j = t.Random(0, 2); j < 2; j++)
            if (EEUnitClass::DAT_009418a0 != NULL && kind.mMadeAt[j] != kSettlement && kind.mMadeAt[j] != kCapitol)
                sKindData[i]->mObjects.push_back(kind.mMadeAt[j]);
    }

    EECPUnitManager *manager = new EECPUnitManager(sCivilization);

    manager->mIsActive = t.OneIn(2);
    manager->mTrainedCount = t.Random(0, 9);
    manager->mToTrainCount = t.Random(0, 9);
    for (i = 0; i < kUnitCount; i++) {
        EEComplexUnit *unit = sUnits[i];
        S32 kind = RandomKind(t);

        sUnits[i].Clear();
        ((U32 *)unit)[1] = 1000;        // references
        unit->mClass = sKindClasses[kind];
        unit->mComplexUnit = unit;
        unit->mPlayer = sComputer;
        unit->mHitPoints = t.OneIn(8) ? 0 : 5;
        unit->mTileX = t.OneIn(20) ? kOffTheMap : t.Random(0, 14);
        unit->mTileY = t.Random(0, 14);
        unit->mUnknown340 = !t.OneIn(4);
        unit->mUnknown33b = t.OneIn(9);
        unit->mUnknown341 = t.OneIn(9);
        unit->mUnknown25c = t.OneIn(2) ? kNoTechnology : t.OneIn(6) ? t.Random(0, 13) : TechnologyOf(RandomKind(t));
        unit->mNext = i + 1 < kUnitCount ? (EEComplexUnit *)sUnits[i + 1] : NULL;
        for (j = t.Random(0, 3); j > 0; j--)
            unit->mBuildingQueue.push_back(TechnologyOf(RandomKind(t)));
        if (t.OneIn(5)) {
            EEUGGather *goal = new EEUGGather(false);

            goal->mResourceTarget = t.OneIn(5) ? NULL : (EEUnit *)sUnits[t.Random(0, kUnitCount - 1)];
            unit->mUnknown1ec = goal;
        }
        if (!t.OneIn(6)) {
            Units *&units = manager->mUnits[sKinds[kind].mIndex];

            if (units == NULL)
                units = new Units;
            units->push_back(unit);
        }
    }
    sComputer->mFirstUnit = sUnits[0];
    for (i = t.Random(0, 8); i > 0; i--) {
        S32 kind = RandomKind(t);
        S32 count = t.Random(1, 5);

        manager->mToTrain[sKinds[kind].mEpoch].push_back(
            QueuedUnits_0049014f(sKinds[kind].mIndex, count, t.OneIn(2) ? 0 : t.Random(1, 3), t.Random(0, 3)));
        manager->mCounts[sKinds[kind].mIndex] += count;
    }
    return manager;
}

static void PutManager(Test &t, EECPUnitManager *manager)
{
    S32 i;
    U32 j;

    for (i = 0; i < kEpochCount; i++) {
        t.Put((U32)manager->mToTrain[i].size());
        for (j = 0; j < manager->mToTrain[i].size(); j++) {
            QueuedUnits_0049014f &units = manager->mToTrain[i][j];

            t.Put(units.mUnitClass);
            t.Put(units.mCount);
            t.Put(units.mTown);
            t.Put((U32)units.mContinent);
        }
    }
    for (std::map<U32, U32>::iterator at = manager->mCounts.begin(); at != manager->mCounts.end(); ++at) {
        t.Put((*at).first);
        t.Put((*at).second);
    }
    for (std::map<U32, Units *>::iterator of = manager->mUnits.begin(); of != manager->mUnits.end(); ++of) {
        t.Put((*of).first);
        for (j = 0; j < (*of).second->size(); j++)
            t.Put(Number((*(*of).second)[j]));
    }
    t.Put(manager->mToTrainCount);
    t.Put(manager->mTrainedCount);
    t.Put(sBuild->mStart.GetX());
    t.Put(sBuild->mStart.GetY());
    t.Put(sCivilization->mIsAdvancing);
    t.Put(sCivilization->mIsTimeNeeded);
    for (i = 0; i < kUnitCount; i++) {
        t.Put(((U32 *)(EEComplexUnit *)sUnits[i])[1]);
        t.Put((U32)sUnits[i]->mBuildingQueue.size());
        for (j = 0; j < sUnits[i]->mBuildingQueue.size(); j++)
            t.Put(sUnits[i]->mBuildingQueue[j]);
        sUnits[i]->mBuildingQueue.clear();
    }
    delete manager;
}

DIFFTEST(ComputerTrainsNow, "EECPUnitManager::FUN_0049014f")
{
    bool (EECPUnitManager::*train)(const QueuedUnits_0049014f &, S32 &);

    t.Function(train);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);
        S32 trained = 77;
        QueuedUnits_0049014f units(sKinds[RandomKind(t)].mIndex, t.Random(0, 7), t.OneIn(2) ? 0 : t.Random(1, 4),
                                   t.Random(0, 3));

        t.Put((manager->*train)(units, trained));
        t.Put(trained);
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerTrains, "EECPUnitManager::FUN_0048fb70")
{
    void (EECPUnitManager::*train)(U32, U32, S32, U16);

    t.Function(train);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);

        (manager->*train)(sKinds[RandomKind(t)].mIndex, t.Random(1, 7), t.Random(0, 3), t.Random(0, 3));
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerTrainsUpdate, "EECPUnitManager::FUN_00490ad6")
{
    void (EECPUnitManager::*update)(U32);

    t.Function(update);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);

        (manager->*update)(1000);
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerSharesQueues, "EECPUnitManager::FUN_0048ee84")
{
    void (EECPUnitManager::*share)(EEUnit *);

    t.Function(share);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);

        (manager->*share)(sUnits[t.Random(0, kUnitCount - 1)]);
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerHasUnit, "EECPUnitManager::FUN_004905df")
{
    void (EECPUnitManager::*add)(EEUnit *, bool);

    t.Function(add);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);

        for (S32 i = 0; i < 4; i++) {
            EEComplexUnit *unit = sUnits[t.Random(0, kUnitCount - 1)];

            if (t.OneIn(9))
                unit->mComplexUnit = NULL;
            (manager->*add)(unit, false);
        }
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerLosesUnit, "EECPUnitManager::FUN_00490866")
{
    void (EECPUnitManager::*remove)(EEUnit *);

    t.Function(remove);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);
        EEComplexUnit *unit = sUnits[t.Random(0, kUnitCount - 1)];

        if (manager->mUnits.find(unit->mClass->mIndex) == manager->mUnits.end())
            manager->mUnits[unit->mClass->mIndex] = new Units;
        if (t.OneIn(9))
            unit->mComplexUnit = NULL;
        (manager->*remove)(unit);
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerFindsCitizen, "EECPUnitManager::FUN_0048f463")
{
    EEComplexUnit *(EECPUnitManager::*find)(const U2DPoint<float> &, U32);
    static const S32 sBuildings[] = { kDock, kNavalYard, kGuardTower, kFarm, kBarracks };

    t.Function(find);
    ReplaceGame(t);
    while (t.Case(10000)) {
        EECPUnitManager *manager = MakeManager(t);
        U2DPoint<float> point(t.RandomFloat(-0.5f, 14.5f), t.OneIn(3) ? (float)t.Random(0, 14) : t.RandomFloat(-0.5f, 14.5f));

        t.Put(Number((manager->*find)(point, sBuildings[t.Random(0, 4)])));
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerIdleCitizens, "EECPUnitManager::FUN_0048f3a6")
{
    void (EECPUnitManager::*find)(std::vector<EEComplexUnit *> &);

    t.Function(find);
    ReplaceGame(t);
    while (t.Case(4000)) {
        EECPUnitManager *manager = MakeManager(t);
        std::vector<EEComplexUnit *> found;

        found.push_back(sUnits[0]);
        (manager->*find)(found);
        for (U32 i = 0; i < found.size(); i++)
            t.Put(Number(found[i]));
        PutManager(t, manager);
    }
}

// says what it's asked for
class TellingGather : public EECPUMGatherUnitsScreenBase {
public:
    TellingGather(bool hasUnits, bool hasQueued, bool isEach)
        : EECPUMGatherUnitsScreenBase(hasUnits, hasQueued, isEach)
    {
    }
    virtual bool FUN_0042dd0b(EEUnitClass *unitClass, QueuedUnits_0049014f *queued)
    {
        Tell(8, unitClass->mIndex, queued->mUnitClass);
        Tell(queued->mCount, queued->mTown, queued->mContinent);
        return true;
    }
    virtual bool FUN_0042dd24(EEUnit *unit)
    {
        Tell(9, Number(unit), 0);
        return true;
    }
    virtual bool FUN_0042dd36(EEUnitClass *unitClass, std::deque<EEComplexUnit *> *units)
    {
        Tell(10, unitClass->mIndex, units->size());
        return true;
    }
};

DIFFTEST(ComputerGathers, "EECPUnitManager::FUN_0048f18f")
{
    void (EECPUnitManager::*ask)(EECPUMGatherUnitsScreenBase &);

    t.Function(ask);
    ReplaceGame(t);
    while (t.Case(6000)) {
        EECPUnitManager *manager = MakeManager(t);
        TellingGather gather(t.OneIn(2), !t.OneIn(3), t.OneIn(2));

        (manager->*ask)(gather);
        PutManager(t, manager);
    }
}

DIFFTEST(ComputerForgetsOrders, "?erase@?$deque@UQueuedUnits_0049014f@@V?$allocator@UQueuedUnits_0049014f@@@std@@@std@@QAE?AViterator@12@V312@0@Z")
{
    Queued::iterator (Queued::*erase)(Queued::iterator, Queued::iterator);
    Queued queue;

    t.Function(erase);
    while (t.Case(4000)) {
        U32 i;

        for (S32 more = t.Random(0, 40); more > 0; more--) {
            QueuedUnits_0049014f units(t.Random(0, 99), t.Random(0, 9), t.Random(0, 9), t.Random(0, 9));

            if (t.OneIn(2))
                queue.push_back(units);
            else
                queue.push_front(units);
        }
        S32 from = t.Random(0, queue.size());
        S32 to = t.OneIn(20) ? queue.size() : t.Random(from, queue.size());
        Queued::iterator next = (queue.*erase)(queue.begin() + from, queue.begin() + to);

        t.Put((S32)(next - queue.begin()));
        t.Put((U32)queue.size());
        for (i = 0; i < queue.size(); i++) {
            t.Put(queue[i].mUnitClass);
            t.Put(queue[i].mCount);
            t.Put(queue[i].mTown);
            t.Put((U32)queue[i].mContinent);
        }
    }
}

DIFFTEST(ComputerListsUnits, "?insert@?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@QAEXV?$vector_iterator@PAVEEComplexUnit@@PAPAV1@AAPAV1@@2@Viterator@?$deque@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@2@1@Z")
{
    typedef std::vector<EEComplexUnit *> List;
    void (List::*insert)(List::iterator, Units::iterator, Units::iterator);

    t.Function(insert);
    while (t.Case(4000)) {
        List list;
        Units units;
        S32 i;

        for (i = t.Random(0, 9); i > 0; i--)
            list.push_back(sUnits[t.Random(0, kUnitCount - 1)]);
        if (t.OneIn(2))
            list.reserve(t.Random(0, 30));
        for (i = t.Random(0, 12); i > 0; i--)
            if (t.OneIn(2))
                units.push_back(sUnits[t.Random(0, kUnitCount - 1)]);
            else
                units.push_front(sUnits[t.Random(0, kUnitCount - 1)]);
        S32 from = t.Random(0, units.size());

        (list.*insert)(list.begin() + t.Random(0, list.size()), units.begin() + from,
                       units.begin() + t.Random(from, units.size()));
        for (i = 0; i < (S32)list.size(); i++)
            t.Put(Number(list[i]));
    }
}
