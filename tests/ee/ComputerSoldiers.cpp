// The computer player's soldiers: which units it chooses for a group, how many
// it may have, when it answers and what it does about wonders; and what it
// researches. The rest of the game is replaced on both sides, and says what it
// was asked.
#include "SmallWorld.h"

#include "../../src/ee/EECPAGTask.h"
#include "../../src/ee/EECPAttackCommander.h"
#include "../../src/ee/EECPCivilizationManager.h"
#include "../../src/ee/EECPCombatManager.h"
#include "../../src/ee/EECPCombatStrategy.h"
#include "../../src/ee/EECPIntelligence.h"
#include "../../src/ee/EECPPlayerInteractionManager.h"
#include "../../src/ee/EECPResearchManager.h"
#include "../../src/ee/EECPUMGatherUnitsScreenBase.h"
#include "../../src/ee/EECPUnitManager.h"
#include "../../src/ee/EECPUnitSelectionGroup.h"
#include "../../src/ee/EECPUnitSelector.h"
#include "../../src/ee/EEComputerPlayer.h"
#include "../../src/ee/EEEvent.h"
#include "../../src/ee/EETeam.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EETown.h"
#include "../../src/ee/EEUnitGoal.h"
#include "../../src/ee/UnitClassRows.h"
#include "../../src/ee/UnitFamilies.h"
#include "Replace.h"
#include "Watch.h"

const S32 kKinds = 24;
const S32 kUnits = 16;
const S32 kEffects = 12;

static Made<EEComputerPlayer> sComputer;
static Made<EECPCivilizationManager> sCivilization;
static Made<EECPUnitManager> sManager;
static Made<EETechTree> sTree;
static Made<EEUnitClass> sKinds[kKinds];
static Made<EETechTreeNode> sKindNodes[kKinds];
static Made<TechData_005bd8cf> sKindData[kKinds];
static Made<EEComplexUnit> sUnits[kUnits];
static Made<EECPIntelligencePlayerFile> sFiles[2];
static Made<EETown> sTowns[6];
static Virtuals sKindFunctions;
static Virtuals sNodeFunctions;
static Virtuals sPlayerFunctions;
static S32 sLimit;
static S32 sCount;
static S32 sQueued;
static S32 sRiches;
static U32 sFree;

// priests, prophets, heroes and carriers are where the functions look for them
static S32 IndexOf(S32 kind)
{
    static const S32 sSpecial[] = { kPriest, kProphet, kHeroStone, kAircraftCarrier1, kCitizen, kFemaleCitizen };

    return kind < 6 ? sSpecial[kind] : 400 + kind;
}
static S32 KindOf(S32 index)
{
    for (S32 i = 0; i < kKinds; i++)
        if (IndexOf(i) == index)
            return i;
    return -1;
}
static S32 Number(void *unit) { return unit == NULL ? -1 : (S32)((Made<EEComplexUnit> *)unit - sUnits); }
static void Tell(S32 what, S32 first, S32 second)
{
    sTest->Put(what);
    sTest->Put(first);
    sTest->Put(second);
}

static void No() {}
// what EEUnitClass::FUN_00404b37 asks for: what carries others is always fit
static const S32 sCarriers[] = { kClassLandTransport, kClassHelicopterTransport, kClassNavalTransport, kClassFortress };

static bool __fastcall IsBuilding(EEUnitClass *unitClass) { return unitClass->mClassType == 2; }
static bool __fastcall GoesByLand(EEUnitClass *unitClass) { return unitClass->mIsInSet9; }
static bool __fastcall CanBeMade(EETechTreeNode *node) { return node->mUnknown06; }
static S32 __fastcall Limit(EEPlayer *, void *, S32) { return sLimit; }
static S32 __fastcall Places(EEPlayer *, void *, bool, bool) { return sCount * 3; }
static S32 __fastcall Pays(EEPlayer *, void *, S32 cost) { return cost + 1; }
static bool __fastcall CanResearch(EEPlayer *, void *, S32 technology, S32 maker, S32, bool, S32, UWideString *)
{
    Tell(1, technology, maker);
    return sKindNodes[technology - 1000]->mUnknown06;
}
static EETechTreeNode *__fastcall Technology(EETechTree *, void *, S32 id)
{
    return id < 1000 || id >= 1000 + kKinds ? NULL : (EETechTreeNode *)sKindNodes[id - 1000];
}

// the units that are free
static U32 __fastcall FreeOfClass(EEAIFOPAvailablePersonnelGatherer *, void *, U32 unitClass)
{
    Tell(2, unitClass, 0);
    sFree = sFree * 5 + 3;
    return sFree & 16 ? unitClass : 0;
}
static U32 __fastcall FreeOfFamily(EEAIFOPAvailablePersonnelGatherer *, void *, S32 family)
{
    Tell(3, family, 0);
    sFree = sFree * 5 + 3;
    return sFree & 16 ? IndexOf(sFree >> 5 & 15) : 0;
}
static U32 __fastcall AnyOfFamily(EECPUnitSelector *, void *, U32 family, EECPUnitSelector::Classes &)
{
    Tell(4, family, 0);
    sFree = sFree * 5 + 3;
    return sFree & 48 ? IndexOf(sFree >> 5 & 15) : 0;
}
static void __fastcall Weigh(EECPUnitSelector *, void *, EEUnitClass *unitClass, std::map<U32, S32> &weights,
                             EECPUnitSelector::Classes &)
{
    weights[unitClass->mField_224] += unitClass->mIndex % 3 + 1;
    weights[unitClass->mField_224 % 5 + 11] += unitClass->mIndex % 2 + 1;
}
static void __fastcall CountUnits(EECPUnitManager *, void *, EECPUMGatherUnitsScreenBase &gather)
{
    Tell(5, sCount, sQueued);
    gather.mCount += sCount;
    gather.mQueued += sQueued;
}
static S32 __fastcall CountAll(EECPUnitManager *, void *, bool isWithUnits, bool isWithQueued)
{
    Tell(6, isWithUnits, isWithQueued);
    return sCount;
}
static S32 __fastcall CountFamily(EECPIntelligencePlayerFile *file, void *, S32 family)
{
    Tell(8, family, 0);
    return file->mUnknown60;
}
static void __fastcall Deal(EECPCombatStrategy *strategy, void *, EECPIntelligencePlayerFile *,
                            EECPIntelligencePlayerFile *)
{
    sTest->Put(strategy->mAirShare);
    sTest->Put(strategy->mNavalShare);
    sTest->Put(strategy->mLandShare);
}
static S32 __fastcall NoSea(EEAIContinentManager *, void *, S32) { return sFree & 1; }
static EEAIContinent *__fastcall Sea(EEAIContinentManager *, void *, U16 continent)
{
    return (EEAIContinent *)(U32)continent;
}
static float __fastcall Distance(EEAIArea *, void *, EEAIArea *) { return 0.0f; }
static bool __fastcall CanSpare(EECPCivilizationManager *, void *, U32 resource, S32 count)
{
    Tell(9, resource, count);
    return count <= sRiches;
}
static void __fastcall Costs(EETechTree *, void *, S32 technology, S32 maker, S32 *costs)
{
    Tell(10, technology, maker);
    for (S32 i = 1; i < kCostCount; i++)
        costs[i] = i + technology % 7;
}
static U32 __fastcall CountOfClass(EECPUnitManager *, void *, S32 unitClass)
{
    Tell(11, unitClass, 0);
    return unitClass % 5 == 0;
}
static void __fastcall Research(EECPResearchManager *, void *, S32 technology) { Tell(12, technology, 0); }
static void __fastcall Note(EECPResearchManager *, void *, S32 technology) { Tell(13, technology, 0); }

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
    for (i = 0; i < kKinds; i++)
        sKindData[i].Clear();
    for (i = 0; i < 2; i++)
        sFiles[i].Clear();
    sComputer.Clear();
    for (i = 0; i < 3; i++)
        sPlayers[i].Clear();
    sKindFunctions.Fill((void *)No);
    sKindFunctions.Set(0x54 / 4, (void *)IsBuilding);
    sKindFunctions.Set(0x5c / 4, (void *)GoesByLand);
    sNodeFunctions.Fill((void *)No);
    sNodeFunctions.Set(1, (void *)CanBeMade);
    sPlayerFunctions.Fill((void *)No);
    sPlayerFunctions.Set(0x50 / 4, (void *)Places);
    sPlayerFunctions.Set(0x54 / 4, (void *)CanResearch);
    sPlayerFunctions.Set(0x6c / 4, (void *)Pays);
    sPlayerFunctions.Set(0x7c / 4, (void *)Limit);
    ReplaceBoth(t, 0x4019a1, "EETechTree::FUN_004019a1", (void *)Technology);
}

static void ReplaceChoice(Test &t)
{
    ReplaceBoth(t, 0x42d1a8, "EEAIFOPAvailablePersonnelGatherer::FUN_0042d1a8", (void *)FreeOfClass);
    ReplaceBoth(t, 0x42d24d, "EEAIFOPAvailablePersonnelGatherer::FUN_0042d24d", (void *)FreeOfFamily);
    ReplaceBoth(t, 0x496002, "EECPUnitSelector::FUN_00496002", (void *)AnyOfFamily);
    ReplaceBoth(t, 0x495b40, "EECPUnitSelector::FUN_00495b40", (void *)Weigh);
    ReplaceBoth(t, 0x48f18f, "EECPUnitManager::FUN_0048f18f", (void *)CountUnits);
}

static EEUnitClass **sClassTable;

// the classes, the units and the computer's player
static void MakeSides(Test &t)
{
    static const S32 sFamilies[] = { kFamily1, kFamily3, kFamily13, kFamily15, kFamily16, kFamily20, 11, 12, 14 };
    static const S32 sTerrains[] = { 1, 2, 4, 2, 1, 2, 3 };
    S32 i;

    MakeWorld(t);
    sPhysics->mRandom = URandom(t.Random(1, 1000000));
    sMap->mUnknown181730 = t.Random(0, 3);
    sFree = t.Random(0, 100000);
    sLimit = t.Random(0, 200);
    sCount = t.Random(0, 8);
    sQueued = t.Random(0, 3);
    sRiches = t.Random(5, 14);
    t.Find("EEUnitClass::DAT_009418a0", sClassTable);
    for (i = 0; i < kKinds; i++) {
        S32 index = IndexOf(i);

        sKinds[i].Clear();
        sKindFunctions.Give((EEUnitClass *)sKinds[i]);
        sKinds[i]->mIndex = index;
        sKinds[i]->mTech = 1000 + i;
        sKinds[i]->mField_224 = i == 2 ? kFamilyHero : i == 3 ? kFamily15 : sFamilies[t.Random(0, 8)];
        sKinds[i]->mClassType = t.OneIn(8) ? 2 : t.OneIn(8) ? 21 : t.OneIn(6) ? sCarriers[t.Random(0, 3)] : 6;
        sKinds[i]->mTerrain = sTerrains[t.Random(0, 6)];
        sKinds[i]->mSpeed = t.OneIn(6) ? 0.0f : 2.5f;
        sKinds[i]->mField_2eb = !t.OneIn(3);
        sKinds[i]->mField_2ec = !t.OneIn(3);
        sKinds[i]->mIsInSet9 = t.OneIn(6);
        sKinds[i]->mIsInSet81 = t.OneIn(2);
        sKinds[i]->mIsInSet38 = t.OneIn(4);
        sKinds[i]->mField_37e = t.OneIn(4);
        sKindNodes[i].Clear();
        sNodeFunctions.Give((EETechTreeNode *)sKindNodes[i]);
        sKindNodes[i]->mUnknown06 = !t.OneIn(4);
        sKindNodes[i]->mData = sKindData[i];
        sKindData[i]->mId = 1000 + i;
        sKindData[i]->mKind = t.OneIn(5) ? 2 : kTechWonder;
        sClassTable[index] = t.OneIn(12) && i != 0 && i != 1 ? NULL : (EEUnitClass *)sKinds[i];
    }
    sComputer.Clear();
    sPlayerFunctions.Give((EEComputerPlayer *)sComputer);
    sTree.Clear();
    sTree->mCurrentEpoch = t.Random(5, 14);
    sComputer->mTechTree = sTree;
    sCivilization.Clear();
    sCivilization->mUnits = sManager;
    sCivilization->mPlayer = sComputer;
    sManager.Clear();
    sComputer->mCivilization = sCivilization;
    sComputer->mUnknownae8 = t.Random(0, 30);
    sComputer->mCitizenShare = t.RandomFloat(0.1f, 0.6f);
    sComputer->mCounterShare = t.RandomFloat(0.1f, 1.0f);
    sComputer->mCounterShareIslands = t.RandomFloat(0.1f, 1.0f);
    sComputer->mCounterSpecializedChance = t.RandomFloat(0.0f, 1.0f);
    sComputer->mSiegePercentage = t.RandomFloat(0.0f, 1.0f);
    sComputer->mPriestChance = t.RandomFloat(0.2f, 1.3f);
    sComputer->mProphetChance = t.RandomFloat(0.2f, 1.3f);
    sComputer->mHeroChance = t.RandomFloat(0.2f, 1.3f);
    sComputer->mCarrierChance = t.RandomFloat(0.2f, 1.3f);
    sComputer->mPriestCapShare = t.RandomFloat(0.0f, 0.2f);
    sComputer->mProphetCapShare = t.RandomFloat(0.0f, 0.2f);
    sComputer->mHeroCapShare = t.RandomFloat(0.0f, 0.2f);
    sComputer->mCarrierCapShare = t.RandomFloat(0.0f, 0.2f);
    sComputer->mPriestsMax = t.Random(0, 5);
    sComputer->mProphetsMax = t.Random(0, 5);
    sComputer->mHeroesMax = t.Random(0, 5);
    sComputer->mCarriersMax = t.Random(0, 5);
    sComputer->mFavoriteLand = t.OneIn(3) ? 0 : IndexOf(t.Random(0, kKinds - 1));
    sComputer->mFavoriteNaval = t.OneIn(3) ? 0 : IndexOf(t.Random(0, kKinds - 1));
    sComputer->mFavoriteAir = t.OneIn(3) ? 0 : IndexOf(t.Random(0, kKinds - 1));
    EEWorld::DAT_00918300.mOptions.mField_409 = t.OneIn(3);
    for (i = 0; i < kUnits; i++) {
        sUnits[i].Clear();
        ((U32 *)(EEComplexUnit *)sUnits[i])[1] = 1000;          // references
        sUnits[i]->mClass = sKinds[t.OneIn(3) ? t.Random(0, 3) : t.Random(0, kKinds - 1)];
        sUnits[i]->mComplexUnit = sUnits[i];
        sUnits[i]->mUnitID = 5000 + i;
    }
}

static EECPUnitSelectionGroup *MakeGroup(Test &t)
{
    EECPUnitSelectionGroup *group = new EECPUnitSelectionGroup;
    EECPCombatStrategy *strategy = new EECPCombatStrategy;
    S32 i;

    MakeSides(t);
    for (i = 0; i < 2; i++) {
        static EECPIntelligencePlayerFile::ClassCount counts[2][8];
        U32 *list = (U32 *)&sFiles[i]->mClasses;

        for (S32 j = 0; j < 8; j++) {
            counts[i][j].mCount = t.Random(1, 9);
            counts[i][j].mUnitClass = IndexOf(t.Random(0, kKinds - 1));
            counts[i][j].mFamily = t.Random(0, 9);
        }
        // a vector's three pointers: nothing else needs its functions
        list[1] = (U32)counts[i];
        list[2] = list[3] = (U32)(counts[i] + t.Random(0, 8));
        sFiles[i]->mAirPower = t.OneIn(4) ? 0 : t.Random(0, 900);
        sFiles[i]->mLandPower = t.OneIn(4) ? 0 : t.Random(0, 900);
        sFiles[i]->mNavalPower = t.OneIn(4) ? 0 : t.Random(0, 900);
        sFiles[i]->mShipCount = t.Random(0, 9);
        sFiles[i]->mUnknown60 = t.Random(0, 4);
    }
    group->mPlayer = sComputer;
    group->mEnemy = sPlayers[1];
    group->mOwnFile = sFiles[0];
    group->mEnemyFile = sFiles[1];
    group->mStrategy = strategy;
    strategy->mKind = t.OneIn(4) ? t.Random(4, 5) : t.Random(0, 1);
    strategy->mSize = t.Random(0, 12);
    strategy->mLeft = t.Random(0, 12);
    strategy->mAirCount = t.Random(-1, 7);
    strategy->mNavalCount = t.Random(-1, 7);
    strategy->mLandCount = t.Random(-1, 9);
    strategy->mUsesFavorites = !t.OneIn(5);
    for (i = t.Random(0, 6); i > 0; i--) {
        std::vector<U32> *&classes = group->mBuildable[t.OneIn(5) ? kFamilyHero : t.Random(1, 30)];

        if (classes == NULL)
            classes = new std::vector<U32>;
        for (S32 j = t.Random(0, 5); j > 0; j--)
            classes->push_back(IndexOf(t.Random(0, kKinds - 1)));
    }
    for (i = t.Random(0, 10); i > 0; i--)
        group->mAvailableUnits.push_back(sUnits[t.Random(0, kUnits - 1)]);
    return group;
}

static void PutNumbers(Test &t, const std::vector<U32> &numbers)
{
    t.Put((U32)numbers.size());
    for (U32 i = 0; i < numbers.size(); i++)
        t.Put(numbers[i]);
}

static void PutGroup(Test &t, EECPUnitSelectionGroup *group)
{
    EECPCombatStrategy *strategy = group->mStrategy;

    PutNumbers(t, group->mClasses);
    PutNumbers(t, group->mUnits);
    for (U32 i = 0; i < group->mAvailableUnits.size(); i++)
        t.Put(Number(group->mAvailableUnits[i]));
    for (EECPUnitSelector::Classes::iterator at = group->mBuildable.begin(); at != group->mBuildable.end(); ++at) {
        t.Put((*at).first);
        PutNumbers(t, *(*at).second);
        delete (*at).second;
    }
    for (S32 j = 0; j < kUnits; j++)
        t.Put(((U32 *)(EEComplexUnit *)sUnits[j])[1]);          // references
    group->mBuildable.clear();
    group->mAvailableUnits.clear();
    t.Put(strategy->mAirCount);
    t.Put(strategy->mNavalCount);
    t.Put(strategy->mLandCount);
    t.Put(strategy->mLeft);
    t.Put(strategy->mSize);
    t.Put(strategy->mAirShare);
    t.Put(strategy->mNavalShare);
    t.Put(strategy->mLandShare);
    t.Put(sPhysics->mRandom.GetSeed());
    t.Put(sFree);
    // it may or may not own the strategy: a leak does no harm here
}

DIFFTEST(ComputerCounters, "EECPUnitSelector::FUN_0049352a")
{
    void (EECPUnitSelector::*choose)(EECPUnitSelectionGroup *, EECPUnitRequirement *);

    t.Function(choose);
    ReplaceGame(t);
    ReplaceChoice(t);
    while (t.Case(20000)) {
        EECPUnitSelector selector(sComputer);
        EECPUnitSelectionGroup *group = MakeGroup(t);
        EECPUnitRequirement wanted;

        (selector.*choose)(group, &wanted);
        t.Put(wanted.mLeft);
        PutGroup(t, group);
    }
}

DIFFTEST(ComputerSpecialUnits, "EECPUnitSelector::FUN_0049400d")
{
    void (EECPUnitSelector::*choose)(EECPUnitSelectionGroup *, EECPUnitRequirement *);

    t.Function(choose);
    ReplaceGame(t);
    ReplaceChoice(t);
    while (t.Case(20000)) {
        EECPUnitSelector selector(sComputer);
        EECPUnitSelectionGroup *group = MakeGroup(t);
        EECPUnitRequirement wanted;

        // these are looked at even when there's no such class
        for (S32 i = 0; i < 4; i++)
            if (i < 2 || !t.OneIn(5))
                sClassTable[IndexOf(i)] = sKinds[i];
        (selector.*choose)(group, &wanted);
        t.Put(wanted.mLeft);
        PutGroup(t, group);
    }
}

DIFFTEST(ComputerFavorites, "EECPUnitSelector::FUN_00492faa")
{
    void (EECPUnitSelector::*choose)(EECPUnitSelectionGroup *);

    t.Function(choose);
    ReplaceGame(t);
    ReplaceChoice(t);
    while (t.Case(20000)) {
        EECPUnitSelector selector(sComputer);
        EECPUnitSelectionGroup *group = MakeGroup(t);

        (selector.*choose)(group);
        PutGroup(t, group);
    }
}

DIFFTEST(ComputerFitClasses, "EECPUnitSelector::FUN_00496134")
{
    void (EECPUnitSelector::*choose)(EECPUnitSelectionGroup *);

    t.Function(choose);
    ReplaceGame(t);
    while (t.Case(20000)) {
        EECPUnitSelector selector(sComputer);
        EECPUnitSelectionGroup *group = MakeGroup(t);

        for (S32 i = 0; i < kKinds; i++)
            sClassTable[IndexOf(i)] = sKinds[i];
        (selector.*choose)(group);
        PutGroup(t, group);
    }
}

DIFFTEST(ComputerShares, "EECPUnitSelector::FUN_00495033")
{
    void (EECPUnitSelector::*choose)(EECPUnitSelectionGroup *);
    S32 i;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x47d0e6, "EECPIntelligencePlayerFile::FUN_0047d0e6", (void *)CountFamily);
    ReplaceBoth(t, 0x473ce2, "EECPCombatStrategy::FUN_00473ce2", (void *)Deal);
    ReplaceBoth(t, 0x425db0, "EEAIContinentManager::FUN_00425db0", (void *)NoSea);
    ReplaceBoth(t, 0x42c48a, "EEAIContinentManager::FUN_0042c48a", (void *)Sea);
    ReplaceBoth(t, 0x41135b, "EEAIArea::FUN_0041135b", (void *)Distance);
    while (t.Case(30000)) {
        EECPUnitSelector selector(sComputer);
        EECPUnitSelectionGroup *group = MakeGroup(t);
        EECPCombatStrategy *strategy = group->mStrategy;

        for (i = 0; i < 6; i++) {
            sTowns[i].Clear();
            sTowns[i]->mArea = t.Random(0, 2);
            sTowns[i]->mUnknown78 = t.Random(0, 40);
        }
        for (i = t.Random(0, 3); i > 0; i--)
            sComputer->mTowns.push_back(sTowns[i - 1]);
        for (i = t.Random(0, 3); i > 0; i--)
            sPlayers[1]->mTowns.push_back(sTowns[2 + i]);
        sComputer->mNavalUnitWeight = t.RandomFloat(0.0f, 1.0f);
        sComputer->mAirUnitWeight = t.RandomFloat(0.0f, 1.0f);
        DAT_00917bc8.mLandTileCount = t.Random(0, 5000);
        DAT_00917bc8.mWaterTileCount = t.OneIn(3) ? 0 : t.Random(0, 5000);
        strategy->mAirShare = t.OneIn(8) ? 100.0f : t.Random(0, 3) * 10.0f;
        strategy->mNavalShare = 0.0f;
        strategy->mLandShare = 0.0f;
        (selector.*choose)(group);
        sComputer->mTowns.clear();
        sPlayers[1]->mTowns.clear();
        PutGroup(t, group);
    }
}

DIFFTEST(ComputerSoldierRoom, "EECPCombatManager::FUN_0047049e")
{
    S32 (EECPCombatManager::*room)();
    static Made<EECPCombatManager> sCombat;

    t.Function(room);
    ReplaceGame(t);
    ReplaceBoth(t, 0x48f84e, "EECPUnitManager::FUN_0048f84e", (void *)CountAll);
    while (t.Case(40000)) {
        MakeSides(t);
        sCount = t.Random(0, 220);
        sCombat->mPlayer = sComputer;
        sCombat->mUnknown61 = t.OneIn(3);
        t.Put(((EECPCombatManager *)sCombat->*room)());
    }
}

static void __fastcall Help(EECPCombatManager *, void *, EEPlayer *from, const U2DPoint<S32> &where, bool a, bool b,
                            bool c, bool d, bool e)
{
    Tell(14, from == sComputer, a + b * 2 + c * 4 + d * 8 + e * 16);
    Tell(15, where.GetX(), where.GetY());
}
static GE3DPoint sFrom;
static void __fastcall WhereFrom(EEUnitGoal *, void *, GE3DPoint &from) { from = sFrom; }

DIFFTEST(ComputerUnsafe, "EECPCombatManager::FUN_0046fd28")
{
    void (EECPCombatManager::*warn)(EEComplexUnit *, bool);
    static Made<EECPCombatManager> sCombat;
    static Made<EEInfluenceTable> sInfluence;
    static Made<EEUnitGoal> sGoal;
    static Virtuals sCombatFunctions;
    static Virtuals sGoalFunctions;
    typedef std::map<U2DPoint<S32>, S32> Unsafe;

    t.Function(warn);
    ReplaceGame(t);
    sCombatFunctions.Fill((void *)No);
    sCombatFunctions.Set(1, (void *)Help);
    sGoalFunctions.Fill((void *)No);
    sGoalFunctions.Set(0x28 / 4, (void *)WhereFrom);
    sCombat.Clear();
    sCombatFunctions.Give((EECPCombatManager *)sCombat);
    sGoalFunctions.Give((EEUnitGoal *)sGoal);
    new (&sCombat->mUnsafe) Unsafe;
    while (t.Case(20000)) {
        MakeSides(t);
        sCombat->mPlayer = sComputer;
        sComputer->mUnknown467 = t.OneIn(20);
        sCombat->mUnknown64 = !t.OneIn(20);
        EEWorld::DAT_00918300.mUnknownb98 = t.OneIn(20);
        EEWorld::DAT_00918300.mUnknownb99 = t.OneIn(20);
        EEWorld::DAT_00918300.mInfluence = t.OneIn(20) ? NULL : (EEInfluenceTable *)sInfluence;
        sInfluence->mTilesPerRegion = t.Random(3, 6);
        for (S32 i = 0; i < 8; i++) {
            EEComplexUnit *unit = t.OneIn(20) ? NULL : (EEComplexUnit *)sUnits[0];

            sUnits[0]->mTileX = t.OneIn(20) ? kOffTheMap : t.Random(0, 9);
            sUnits[0]->mTileY = t.Random(0, 9);
            sUnits[0]->mUnknown1ec = t.OneIn(4) ? NULL : (EEUnitGoal *)sGoal;
            sFrom = GE3DPoint(t.OneIn(5) ? 0.0f : t.RandomFloat(-1.0f, 12.0f),
                              t.OneIn(5) ? 0.0f : t.RandomFloat(-1.0f, 12.0f), 0.0f);
            (sCombat->*warn)(unit, t.OneIn(2));
        }
        t.Put((U32)sCombat->mUnsafe.size());
        for (S32 x = -4; x < 5; x++)
            for (S32 y = -4; y < 5; y++) {
                Unsafe::iterator at = sCombat->mUnsafe.find(U2DPoint<S32>(x, y));

                if (at != sCombat->mUnsafe.end()) {
                    Tell(x, y, (*at).second);
                    sCombat->mUnsafe.erase(at);
                }
            }
    }
    EEWorld::DAT_00918300.mInfluence = NULL;
}

const S32 kGroups = 24;
static Made<EECPAttackSubGroup> sGroups[kGroups];
static S32 sGroupCount;
static S32 sTeam;
static bool sHasTown;

static void PutTask(const EECPAGTask &task)
{
    Tell(Number(task.mTarget), task.mPlayer == NULL ? -1 : (S32)task.mPlayer->mPlayerNumber, task.mUnknown28);
    Tell(task.mUnknown2c, task.mUnknown30, task.mLocation.mKind);
    Tell(task.mLocation.mTile.GetX(), task.mLocation.mTile.GetY(), task.mLocation.mArea);
}
static void __fastcall GetTask(EECPAttackSubGroup *group, void *, const EECPAGTask &task)
{
    sTest->Put((S32)((Made<EECPAttackSubGroup> *)group - sGroups));
    PutTask(task);
}
static void __fastcall GiveGroups(EECPAttackCommander *, void *, std::vector<EECPAttackSubGroup *> &groups,
                                  EECPWonderScreen &screen)
{
    Tell(16, screen.mUnknown0, screen.mIsNearWater);
    for (S32 i = 0; i < sGroupCount; i++)
        groups.push_back(sGroups[i]);
}
static void __fastcall NewGroup(EECPAttackCommander *, void *, const EECPAGTask &task, S32 kind)
{
    Tell(17, kind, 0);
    PutTask(task);
}
static void __fastcall Say(EECPPlayerInteractionManager *, void *, S32 message, U32 pause) { Tell(18, message, pause); }
static EEPlayer *__fastcall AnyEnemy(EECPIntelligence *, void *, EEPlayer *player)
{
    return player == sComputer ? (EEPlayer *)sPlayers[2] : NULL;
}
static U32 __fastcall TeamOf(EEPlayer *) { return sTeam; }
static EETown *__fastcall NearTown(EEComplexUnit *) { return sHasTown ? (EETown *)sTowns[0] : NULL; }

DIFFTEST(ComputerDefendsWonder, "EECPCombatManager::FUN_0047283e")
{
    void (EECPCombatManager::*defend)(EEComplexUnit *);
    static Made<EECPCombatManager> sCombat;
    static Virtuals sGroupFunctions;
    S32 i;
    S32 j;

    t.Function(defend);
    ReplaceGame(t);
    sGroupFunctions.Fill((void *)No);
    sGroupFunctions.Set(5, (void *)GetTask);
    for (i = 0; i < kGroups; i++)
        sGroupFunctions.Give((EECPAttackSubGroup *)sGroups[i]);
    ReplaceBoth(t, 0x4738d6, "EECPAttackCommander::FUN_004738d6", (void *)GiveGroups);
    ReplaceBoth(t, 0x450f36, "EECPAttackCommander::FUN_00450f36", (void *)NewGroup);
    Replace(t, "EECPPlayerInteractionManager::FUN_00484eb3", (void *)Say);
    ReplaceBoth(t, 0x47d99a, "EECPIntelligence::FUN_0047d99a", (void *)AnyEnemy);
    ReplaceBoth(t, 0x55701a, "EEPlayer::FUN_0055701a", (void *)TeamOf);
    ReplaceBoth(t, 0x5ecb95, "EEComplexUnit::FUN_005ecb95", (void *)NearTown);
    EEWorld::DAT_00918300.mTeams.clear();
    for (i = 0; i < 2; i++) {
        EEWorld::DAT_00918300.mTeams.push_back(EETeam());
        EEWorld::DAT_00918300.mTeams[i].mPlayers.push_back(i + 1);
        if (i == 1)
            EEWorld::DAT_00918300.mTeams[i].mPlayers.push_back(0);
    }
    while (t.Case(20000)) {
        EEComplexUnit *wonder = sUnits[t.Random(0, kUnits - 1)];

        MakeSides(t);
        sCombat->mPlayer = sComputer;
        sComputer->mDifficulty = t.Random(0, 3);
        for (i = 0; i < 3; i++)
            for (j = t.Random(0, 3); j > 0; j--)
                sPlayers[i]->mUnknown8f8.mItems.push_back(sUnits[j]);
        for (i = 0; i < 3; i++)
            sPlayers[i]->mTechTree = sTree;
        wonder->mPlayer = sPlayers[t.Random(0, 2)];
        wonder->mTileX = t.Random(0, 8);
        wonder->mTileY = t.Random(0, 8);
        sTowns[0]->mIsNearWater = t.OneIn(2);
        sHasTown = !t.OneIn(5);
        sTeam = t.Random(0, 1);
        sGroupCount = t.Random(0, kGroups);
        EEWorld::DAT_00918300.mUnknownb88 = t.Random(1, 7);
        (sCombat->*defend)(wonder);
        t.Put(sCombat->mUnknown61);
        t.Put(sPhysics->mRandom.GetSeed());
        for (i = 0; i < 3; i++)
            sPlayers[i]->mUnknown8f8.mItems.clear();
    }
}

DIFFTEST(ComputerChoosesTechnology, "EECPResearchManager::FUN_004858d9")
{
    void (EECPResearchManager::*choose)();
    static Made<EECPResearchManager> sResearch;
    static U32 effectsOf[kKinds][3];
    static const S32 sAttributes[] = { kAttributeTime0, kAttributeTime1, kAttributeTime2, kAttributeTime3,
                                       kAttributeTime4, kAttributeTime5, kAttributeTime6, 0, 1, 2 };
    EEEvent *events;
    DbEffectRow *effects;
    S32 i;
    S32 j;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x46d68f, "EECPCivilizationManager::FUN_0046d68f", (void *)CanSpare);
    ReplaceBoth(t, 0x5bbc04, "EETechTree::FUN_005bbc04", (void *)Costs);
    ReplaceBoth(t, 0x48f885, "EECPUnitManager::FUN_0048f885", (void *)CountOfClass);
    ReplaceBoth(t, 0x485f57, "EECPResearchManager::FUN_00485f57", (void *)Research);
    ReplaceBoth(t, 0x486b90, "EECPResearchManager::FUN_00486b90", (void *)Note);
    t.Find("EEEvent::DAT_0093b1b8", events);
    t.Find("DAT_00919e70", effects);
    sResearch.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        for (i = 0; i < kEffects; i++) {
            effects[i].type = t.OneIn(3) ? kEffectButton : kEffectAttribute;
            effects[i].object = t.OneIn(3) ? 400 : t.OneIn(2) ? kCitizen : kFemaleCitizen;
            effects[i].attribute = sAttributes[t.Random(0, 9)];
        }
        for (i = 0; i < kKinds; i++) {
            sKindData[i]->mEvent = t.OneIn(3) ? -1 : i;
            sKindData[i]->mField_104 = IndexOf(t.Random(0, kKinds - 1));
            sKindData[i]->mObjects.clear();
            for (j = t.Random(0, 3); j > 0; j--)
                sKindData[i]->mObjects.push_back(IndexOf(t.Random(0, kKinds - 1)));
            events[i].mEffects = effectsOf[i];
            events[i].mEffectCount = t.OneIn(2) ? 0 : t.Random(0, 3);
            for (j = 0; j < 3; j++)
                effectsOf[i][j] = t.Random(0, kEffects - 1);
        }
        sResearch->mCivilization = sCivilization;
        sResearch->mPlayer = sComputer;
        sResearch->mTechTree = sTree;
        sResearch->mIsActive = !t.OneIn(9);
        sResearch->mCandidates.clear();
        for (i = t.Random(0, 7); i > 0; i--)
            sResearch->mCandidates.push_back(t.OneIn(9) ? 5 : 1000 + t.Random(0, kKinds - 1));
        (sResearch->*choose)();
        for (i = 0; i < (S32)sResearch->mCandidates.size(); i++)
            t.Put(sResearch->mCandidates[i]);
        t.Put(sPhysics->mRandom.GetSeed());
    }
}

DIFFTEST(ComputerResearchable, "EECPResearchManager::FUN_004869b1")
{
    bool (EECPResearchManager::*is)(S32);
    static Made<EECPResearchManager> sResearch;
    static const S32 sIds[] = { 0, -1, 2027, 3, 1, 14, 1500 };
    S32 i;
    S32 j;

    t.Function(is);
    ReplaceGame(t);
    sResearch.Clear();
    while (t.Case(40000)) {
        MakeSides(t);
        for (i = 0; i < kKinds; i++) {
            sKindData[i]->mId = t.OneIn(4) ? sIds[t.Random(0, 6)] : t.Random(1, 60);
            sKindData[i]->mMakesObject = t.OneIn(4);
            sKindData[i]->mField_104 = IndexOf(t.Random(0, kKinds - 1));
            sKindData[i]->mObjects.clear();
            for (j = t.Random(0, 3); j > 0; j--)
                sKindData[i]->mObjects.push_back(IndexOf(t.OneIn(2) ? t.Random(4, 5) : t.Random(0, kKinds - 1)));
        }
        sResearch->mPlayer = sComputer;
        t.Put((sResearch->*is)(t.OneIn(9) ? 7 : 1000 + t.Random(0, kKinds - 1)));
    }
}

static Made<EEAIContinent> sAreas[5];
static EEAIArea *Area(S32 which)
{
    sFree = sFree * 5 + 3;
    sTest->Put(which);
    return sFree & 48 ? (EEAIArea *)(EEAIContinent *)sAreas[which] : NULL;
}
static EEAIArea *__fastcall AreaAt0(EEAIContinentManager *, void *, U32 x, U32 y)
{
    Tell(19, x, y);
    return Area(0);
}
static EEAIArea *__fastcall AreaAt1(EEAIContinentManager *, void *, const U2DPoint<S32> &) { return Area(1); }
static EEAIArea *__fastcall AreaAt2(EEAIContinentManager *, void *, const U2DPoint<S32> &) { return Area(2); }
static EEAIArea *__fastcall AreaAt3(EEAIContinentManager *, void *, const U2DPoint<S32> &) { return Area(3); }
static EEAIArea *__fastcall AreaAt4(EEAIContinentManager *, void *, const U2DPoint<S32> &) { return Area(4); }
static bool __fastcall IsInHull(void *hull, void *, const U2DPoint<S32> &)
{
    for (S32 i = 0; i < 6; i++)
        if (hull == &sTowns[i]->mHull)
            return sTowns[i]->mUnknown78 != 0;
    return false;
}

DIFFTEST(ComputerLocationArea, "EECPILocation::FUN_0047c6cc")
{
    void (EECPILocation::*find)();
    static Virtuals sHullFunctions;
    static const S32 sEverything[] = { 20, -9, 20, -9 };        // its bounds: up to y, x from and to, and from y
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    ReplaceBoth(t, 0x41c537, "EEAIContinentManager::FUN_0041c537", (void *)AreaAt0);
    ReplaceBoth(t, 0x4257c2, "EEAIContinentManager::FUN_004257c2", (void *)AreaAt1);
    ReplaceBoth(t, 0x425cc3, "EEAIContinentManager::FUN_00425cc3", (void *)AreaAt2);
    ReplaceBoth(t, 0x425d38, "EEAIContinentManager::FUN_00425d38", (void *)AreaAt3);
    ReplaceBoth(t, 0x426254, "EEAIContinentManager::FUN_00426254", (void *)AreaAt4);
    sHullFunctions.Fill((void *)No);
    sHullFunctions.Set(0x2c / 4, (void *)IsInHull);
    while (t.Case(40000)) {
        EECPILocation location;

        MakeSides(t);
        DAT_00917bc8.mWidth = 9;
        DAT_00917bc8.mHeight = 9;
        for (i = 0; i < 5; i++)
            sAreas[i]->mID = 100 + i;
        for (i = 0; i < 6; i++) {
            sTowns[i].Clear();
            sTowns[i]->mID = 200 + i;
            sTowns[i]->mUnknown78 = t.OneIn(3);
            sHullFunctions.Give(&sTowns[i]->mHull);
            memcpy((U32 *)&sTowns[i]->mHull + 5, sEverything, sizeof(sEverything));
        }
        for (i = t.Random(0, 6); i > 0; i--)
            sPlayers[1]->mTowns.push_back(sTowns[i - 1]);
        location.mTile.SetXY(t.Random(-1, 9), t.Random(-1, 9));
        location.mKind = t.Random(0, 9);
        location.mPlayer = 1;
        location.mArea = 77;
        (location.*find)();
        t.Put(location.mArea);
        t.Put(location.mKind);
        sPlayers[1]->mTowns.clear();
    }
}
