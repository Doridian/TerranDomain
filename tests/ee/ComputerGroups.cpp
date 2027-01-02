// The groups that a computer player's soldiers are in: whom they attack, where
// they go next, who answers a flare. The rest of the game is replaced on both
// sides, and says what it was asked.
#include "ComputerWorld.h"

#include "../../src/ee/EECPAGOrder.h"
#include "../../src/ee/EEUGLoadTransport.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUGUnloadTransport.h"
#include "../../src/ee/EEUnitClassUpgrade.h"

// a group with some of the parts
static EECPAttackGroup *MakeGroup(Test &t, Made<EECPAttackGroup> &made)
{
    EECPAttackGroup *group = made;

    group->mSubGroups.clear();
    for (S32 i = 0; i < kGroups; i++)
        if (!t.OneIn(4))
            group->mSubGroups.push_back(sParts[i]);
    group->mCommander = sCommander;
    group->mTask.mPlayer = sSides[2];
    group->mTask.mUnknown28 = t.Random(0, 13);
    group->mTask.mLocation.mTile.SetXY(t.Random(-3, kSize + 2), t.Random(-3, kSize + 2));
    group->mTask.mLocation.mArea = 9;
    group->mContinent = t.OneIn(2) ? 0 : (U16)t.Random(1, kContinents - 1);
    return group;
}

DIFFTEST(ComputerNearGroup, "EECPAttackGroup::FUN_00453cf1")
{
    bool (EECPAttackGroup::*take)(EEComplexUnit *, EEComplexUnit *);
    static Made<EECPAttackGroup> sGroup;

    t.Function(take);
    ReplaceGame(t);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        for (S32 i = 0; i < kGroups; i++) {
            sParts[i]->mKind = t.Random(0, 2);
            sParts[i]->mUnknown178.SetXY(t.Random(0, 3) * 9, t.Random(0, 3) * 6);
        }
        t.Put((group->*take)(NULL, sThings[0]));
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerShipsTask, "EECPAttackGroup::FUN_0045462a")
{
    void (EECPAttackGroup::*choose)(EECPAttackSubGroup *);
    static Made<EECPAttackGroup> sGroup;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x470160, "EECPCombatManager::FUN_00470160", (void *)ScenarioTask);
    ReplaceBoth(t, 0x456069, "EECPAttackGroup::FUN_00456069", (void *)SeaTarget);
    ReplaceBoth(t, 0x4115b4, "EEAIArea::FUN_004115b4", (void *)AnyTile);
    ReplaceBoth(t, 0x425541, "EEAIContinentManager::FUN_00425541", (void *)Neighbours);
    sGroup.Clear();
    while (t.Case(40000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        sCombat->mDefenseTasks.resize(t.OneIn(2) ? 0 : t.Random(1, 12));
        (group->*choose)(sParts[t.Random(0, kGroups - 1)]);
        t.Put(sPhysics->mRandom.GetSeed());
        ForgetSides();
    }
    sCombat->mDefenseTasks.clear();
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerGroupParts, "EECPAttackGroup::FUN_00455251")
{
    void (EECPAttackGroup::*make)(const EECPUnitSelectionGroup &);
    static Made<EECPAttackGroup> sGroup;
    static Made<EECPUnitSelectionGroup> sUnits;

    t.Function(make);
    ReplaceGame(t);
    ReplaceBoth(t, 0x454c70, "EECPAttackGroup::FUN_00454c70", (void *)MakeParts);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);

        (group->*make)(*(EECPUnitSelectionGroup *)sUnits);
        PutTask(group->mTask);
        t.Put((U32)group->mSubGroups.size());
        for (U32 i = 0; i < group->mSubGroups.size(); i++)
            t.Put(PartNumber(group->mSubGroups[i]));
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

DIFFTEST(ComputerNextPlace, "EECPAttackGroup::FUN_00455ecf")
{
    bool (EECPAttackGroup::*choose)(EECPAttackSubGroup *, const EECPILocation &, EECPILocation &);
    static Made<EECPAttackGroup> sGroup;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x45590b, "EECPAttackGroup::FUN_0045590b", (void *)EnemyPlaces);
    ReplaceBoth(t, 0x47c537, "EECPILocation::FUN_0047c537", (void *)IsPlaceOnMap);
    sGroup.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);
        EECPILocation from;
        EECPILocation place;

        from.mTile.SetXY(t.Random(0, 9), t.Random(0, 9));
        place.mArea = 5;
        place.mKind = 3;
        t.Put((group->*choose)(t.OneIn(4) ? NULL : (EECPAttackSubGroup *)sParts[0], from, place));
        Tell(place.mArea, place.mKind, place.mTile.GetX());
        t.Put(place.mTile.GetY());
        ForgetSides();
    }
    ((EECPAttackGroup *)sGroup)->mSubGroups.clear();
}

// a part that's made in place of the constructors of all five kinds, which only the last lines tell apart
static EECPAttackSubGroup *MadePart(EECPAttackSubGroup *part, S32 which, EECPAttackGroup *group, S32 kind)
{
    Tell(23, which, kind);
    memset((void *)part, 0, sizeof(EECPAttackSubGroup));
    sPartFunctions.Give(part);
    part->mGroup = group;
    part->mKind = kind;
    return part;
}
#define MADE_PART(name, which)                                                                                        \
    static EECPAttackSubGroup *__fastcall name(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)    \
    {                                                                                                                 \
        return MadePart(part, which, group, kind);                                                                    \
    }
MADE_PART(MadeLand, 0)
MADE_PART(MadeSea, 1)
MADE_PART(MadeAir, 2)
MADE_PART(MadeHelicopter, 3)
MADE_PART(MadeSubmarine, 4)

static Made<EETown> sTowns[5];
static Made<EEAIChokePoint> sChokePoints[7];
static Virtuals sAreaFunctions;
static U2DPoint<S32> *__fastcall NearestTile(EEAIArea *area, void *, U2DPoint<S32> *tile, const U2DPoint<S32> &from)
{
    Tell(25, from.GetX(), from.GetY());
    tile->SetXY((S32)area->mType, 0);
    return tile;
}
static void __fastcall ChokePoints(EEAIContinentManager *, void *, std::vector<EEAIChokePoint *> &chokePoints,
                                   U16 continent, bool isCleared)
{
    Tell(24, continent, isCleared);
    for (S32 i = Next(3) == 0 ? 0 : Next(8); i > 0; i--)
        chokePoints.push_back(sChokePoints[i - 1]);
}

DIFFTEST(ComputerNewGuard, "EECPAttackGroup::FUN_00453e10")
{
    bool (EECPAttackGroup::*take)(EEComplexUnit *);
    static Made<EECPAttackGroup> sGroup;
    static const S32 sTypes[] = { kClassLandTransport, kClassSubmergedNaval, 0 };
    static const S32 sIndices[] = { kHurricane, kAntiMatterStorm, 1 };
    S32 i;

    t.Function(take);
    ReplaceGame(t);
    ReplaceBoth(t, 0x425834, "EEAIContinentManager::FUN_00425834", (void *)ChokePoints);
    ReplaceBoth(t, 0x4115b4, "EEAIArea::FUN_004115b4", (void *)AnyTile);
    ReplaceBoth(t, 0x446ad5, "??0EECPASGLand@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeLand);
    ReplaceBoth(t, 0x44e774, "??0EECPASGSea@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeSea);
    ReplaceBoth(t, 0x4422a5, "??0EECPASGAir@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeAir);
    ReplaceBoth(t, 0x446535, "??0EECPASGHelicopter@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeHelicopter);
    ReplaceBoth(t, 0x4506e8, "??0EECPASGSubmarine@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeSubmarine);
    sContinentFunctions.Set(0x20 / 4, (void *)AnyTile);
    sAreaFunctions.Fill((void *)No);
    sAreaFunctions.Set(0x14 / 4, (void *)NearestTile);
    sAreaFunctions.Set(0x20 / 4, (void *)AnyTile);
    for (i = 0; i < 5; i++) {
        sTowns[i].Clear();
        sAreaFunctions.Give((EETown *)sTowns[i]);
        sTowns[i]->mID = 200 + i;
    }
    for (i = 0; i < 7; i++) {
        sChokePoints[i].Clear();
        sAreaFunctions.Give((EEAIChokePoint *)sChokePoints[i]);
        sChokePoints[i]->mID = 300 + i;
    }
    sGroup.Clear();
    while (t.Case(30000)) {
        MakeSides(t);
        EECPAttackGroup *group = MakeGroup(t, sGroup);
        EEComplexUnit *unit = sThings[0];
        U32 had;

        for (i = 0; i < kThings; i++) {
            sThings[i]->mPlayer = sSides[3];
            sThings[i]->mUnknown1d8 = NULL;
        }
        if (t.OneIn(3))
            unit->mUnknown1d8 = sThings[1];
        sClasses[0]->mClassType = sTypes[t.OneIn(2) ? 2 : t.Random(0, 2)];
        sClasses[0]->mIndex = sIndices[t.OneIn(2) ? 2 : t.Random(0, 2)];
        sClasses[0]->mIsInSet9 = t.OneIn(2);
        sNoEnemy = t.OneIn(4);
        for (i = 0; i < kGroups; i++) {
            sParts[i]->mKind = t.OneIn(3) ? t.Random(0, 8) : 20;
            for (S32 j = t.OneIn(2) ? t.Random(6, 11) : 0; j > 0; j--)
                Units(i).push_back(0);
        }
        // no two are worth the same on a continent, or as far away, as it's not said which one is first
        for (i = 0; i < 5; i++) {
            sTowns[i]->mArea = (U16)t.Random(0, kContinents - 1);
            sTowns[i]->mUnknown78 = t.Random(0, 9) * 10 + i;
        }
        for (i = 0; i < 7; i++)
            sChokePoints[i]->mType = t.Random(0, 9) * 10 + i;
        sComputer->mTowns.clear();
        for (i = t.OneIn(4) ? 0 : t.Random(1, 5); i > 0; i--)
            sComputer->mTowns.push_back(sTowns[i - 1]);
        had = group->mSubGroups.size();
        t.Put((group->*take)(unit));
        PutTask(group->mTask);
        t.Put((U32)group->mSubGroups.size());
        t.Put(sPhysics->mRandom.GetSeed());
        for (U32 k = had; k < group->mSubGroups.size(); k++) {
            t.Put(group->mSubGroups[k]->mKind);
            t.Put(group->mSubGroups[k]->mGroup == group);
        }
        group->mSubGroups.clear();
        sComputer->mTowns.clear();
        ForgetSides();
    }
    sNoEnemy = false;
}

// virtual functions of the original's class for the test's: dynamic_cast needs what is in front of them
static U32 *TakeVirtuals(U32 (&table)[0x101], U32 original)
{
    table[0] = ((U32 *)original)[-1];
    for (S32 i = 1; i < 0x101; i++)
        table[i] = (U32)No;
    return table + 1;
}
static U32 sLandTable[0x101];
static U32 sSeaTable[0x101];
static U32 sFlyingTable[0x101];
static U32 sFloatingTable[0x101];
static U32 sCarrierTable[0x101];
static Made<EECPASGLand> sLandPart;
static std::deque<EEComplexUnit *> sAirports;

static void PutNumbers(const std::vector<U32> &numbers)
{
    sTest->Put((U32)numbers.size());
    for (U32 i = 0; i < numbers.size(); i++)
        sTest->Put(numbers[i]);
}
static void __fastcall Room(EECPASGLand *, void *, S32 &air, S32 &sea, S32 &onlyAir)
{
    air = Next(9);
    sea = Next(3) == 0 ? 0 : Next(12);
    onlyAir = Next(3) == 0 ? 0 : Next(12);
}
static void __fastcall AsksForUnits(EECPAttackSubGroup *part, void *, const std::vector<U32> &classes,
                                    const std::vector<U32> &units, U16 area, S32 kind)
{
    Tell(26, part->mKind, area * 10 + kind);
    PutNumbers(classes);
    PutNumbers(units);
}
static void __fastcall Takes(void *, void *, EECPASGLand *group) { Tell(27, group == sLandPart, 0); }
static EECPAttackSubGroup *MadeTransport(EECPAttackSubGroup *part, S32 which, EECPAttackGroup *group, S32 kind,
                                         U32 *table)
{
    Tell(28, which, kind);
    memset((void *)part, 0, sizeof(EECPASGAirTransport));
    *(U32 **)part = table;
    ((U32 *)part)[1] = 1;               // references
    *(U32 **)((char *)part + sizeof(EECPAttackSubGroup)) = sCarrierTable + 1;
    part->mGroup = group;
    part->mKind = kind;
    return part;
}
static EECPAttackSubGroup *__fastcall MadeFlying(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)
{
    return MadeTransport(part, 0, group, kind, sFlyingTable + 1);
}
static EECPAttackSubGroup *__fastcall MadeFloating(EECPAttackSubGroup *part, void *, EECPAttackGroup *group, S32 kind)
{
    return MadeTransport(part, 1, group, kind, sFloatingTable + 1);
}
static std::deque<EEComplexUnit *> *__fastcall Airports(EECPUnitManager *, void *, U32 unitClass)
{
    Tell(29, unitClass, 0);
    sAirports.clear();
    if (Next(2) != 0)
        sAirports.push_back(sThings[0]);
    return Next(3) == 0 ? NULL : &sAirports;
}
static S32 __fastcall TransportNow(EECPCivilizationManager *) { return Next(6); }
static S32 __fastcall TransportFor(EECPCivilizationManager *, void *, bool isBySea, bool isByAir)
{
    Tell(30, isBySea, isByAir);
    return Next(6);
}
static void __fastcall ChooseUnits(EECPUnitSelector *, void *, EECPUnitSelectionGroup *units)
{
    EECPCombatStrategy *strategy = units->mStrategy;
    S32 i;

    Tell(31, units->mPlayer == sComputer, units->mEnemy == NULL ? -1 : (S32)units->mEnemy->mPlayerNumber);
    Tell(strategy->mSize, strategy->mLeft, strategy->mUsesFavorites * 10 + strategy->mKind);
    sTest->Put((U32)strategy->mRequirements.size());
    for (i = 0; i < (S32)strategy->mRequirements.size(); i++)
        Tell(strategy->mRequirements[i].mClassType, strategy->mRequirements[i].mKind,
             strategy->mRequirements[i].mUnitClass);
    // what it was given last time is still there, as in the game
    for (i = Next(3); i > 0; i--)
        units->mClasses.push_back(1 + Next(4));
    for (i = Next(4); i > 0; i--)
        units->mUnits.push_back(Next(kThings + 1));
}
static EEUnit *__fastcall UnitByNumber(void *, void *, U32 id)
{
    return id < (U32)kThings ? (EEUnit *)(EEComplexUnit *)sThings[id] : NULL;
}
static void __fastcall WatersBetween(EEAIContinentManager *, void *, U16 first, U16 second,
                                     std::vector<U16> &continents, EEAIFOContinentScreenContinentsShareAdjacentID &screen)
{
    Tell(32, first, second);
    Tell(screen.mFirst, screen.mSecond, screen.mUnknown8);
    continents.clear();
    for (S32 i = Next(3); i > 0; i--)
        continents.push_back((U16)Next(5));
}

DIFFTEST(ComputerAsksForTransports, "EECPAttackGroup::FUN_0045656e")
{
    EECPASGTransport *(EECPAttackGroup::*ask)(EECPAttackSubGroup *);
    static Made<EECPAttackGroup> sGroup;
    static Made<EECPUnitManager> sUnits;
    static Made<EETechTree> sTree;
    EEUnitClass **classes;
    S32 i;

    t.Function(ask);
    ReplaceGame(t);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    ReplaceBoth(t, 0x48f8af, "EECPUnitManager::FUN_0048f8af", (void *)Airports);
    ReplaceBoth(t, 0x46d0ef, "EECPCivilizationManager::FUN_0046d0ef", (void *)TransportNow);
    ReplaceBoth(t, 0x46d327, "EECPCivilizationManager::FUN_0046d327", (void *)TransportFor);
    ReplaceBoth(t, 0x494f0d, "EECPUnitSelector::FUN_00494f0d", (void *)ChooseUnits);
    ReplaceBoth(t, 0x53b889, "RTSWorld::FUN_0053b889", (void *)UnitByNumber);
    ReplaceBoth(t, 0x425a1c, "EEAIContinentManager::FUN_00425a1c", (void *)WatersBetween);
    ReplaceBoth(t, 0x444d19, "??0EECPASGAirTransport@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeFlying);
    ReplaceBoth(t, 0x44f741, "??0EECPASGSeaTransport@@QAE@PAVEECPAttackGroup@@J@Z", (void *)MadeFloating);
    TakeVirtuals(sLandTable, 0x826ca8)[0x1f4 / 4] = (U32)Room;
    TakeVirtuals(sSeaTable, 0x826f10);
    TakeVirtuals(sFlyingTable, 0x826818)[8 / 4] = (U32)AsksForUnits;
    TakeVirtuals(sFloatingTable, 0x8270f8)[8 / 4] = (U32)AsksForUnits;
    TakeVirtuals(sCarrierTable, 0x826a18)[0x20 / 4] = (U32)Takes;
    sGroup.Clear();
    sUnits.Clear();
    sTree.Clear();
    while (t.Case(30000)) {
        EECPAttackGroup *group;
        EECPASGTransport *transport;

        MakeSides(t);
        group = MakeGroup(t, sGroup);
        sCivilization->mUnits = sUnits;
        sComputer->mTechTree = sTree;
        sTree->mCurrentEpoch = t.Random(10, 13);
        DAT_00917bc8.mWaterTileCount = t.Random(0, 3);
        for (i = 1; i <= 4; i++) {
            classes[i] = t.OneIn(8) ? NULL : (EEUnitClass *)sClasses[i];
            sClasses[i]->mField_1b0 = t.Random(0, 5);
        }
        for (i = 0; i < kThings; i++)
            sThings[i]->mUnitID = 5000 + i;
        sLandPart.Clear();
        *(U32 **)(EECPASGLand *)sLandPart = t.OneIn(9) ? sSeaTable + 1 : sLandTable + 1;
        sLandPart->mUnknown1f4.mTile.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        sLandPart->mEmbark.SetXY(t.Random(0, 1) * t.Random(0, kSize - 1), t.Random(0, 1) * t.Random(0, kSize - 1));
        sLandPart->mLand.SetXY(t.Random(0, 1) * t.Random(0, kSize - 1), t.Random(0, 1) * t.Random(0, kSize - 1));
        transport = (group->*ask)((EECPASGLand *)sLandPart);
        t.Put(transport != NULL);
        t.Put(sLandPart->mUnknown248);
        t.Put((U32)group->mSubGroups.size());
        if (transport != NULL) {
            EECPAttackSubGroup *last = group->mSubGroups[group->mSubGroups.size() - 1];

            t.Put(last->mKind);
            t.Put((S32)((char *)transport - (char *)last));
            t.Put(last->GetReferenceCount());
        }
        for (i = 1; i <= 4; i++)
            classes[i] = NULL;
        group->mSubGroups.clear();
        ForgetSides();
    }
}

DIFFTEST(ContinentsShareWater, "EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID::FUN_00459075")
{
    typedef EEAIFOContinentScreenContinentsShareAdjacentOceanContinentID Screen;
    bool (Screen::*is)(U16);
    static Made<Screen> sScreen;
    static bool sConnected[kContinents * kContinents];

    t.Function(is);
    ReplaceGame(t);
    while (t.Case(20000)) {
        MakeSides(t);
        sScreen.Clear();
        sScreen->mFirst = (U16)t.Random(0, kContinents - 1);
        sScreen->mSecond = (U16)t.Random(0, kContinents - 1);
        for (S32 i = 0; i < kContinents * kContinents; i++)
            sConnected[i] = t.OneIn(2);
        DAT_00917bc8.mUnknownfc = sConnected;
        DAT_00917bc8.mContinentCount = kContinents;
        t.Put((sScreen->*is)((U16)t.Random(0, kContinents - 1)));
        DAT_00917bc8.mUnknownfc = NULL;
        ForgetSides();
    }
}

// one of the constructors of what a group knows of a unit, by its address, with a unit or without
template <S32 kAddress>
struct MadeUnit {
    static void *__fastcall With(void *made, void *, EEComplexUnit *unit, EECPAttackSubGroup *group)
    {
        Tell(33, kAddress, Number(unit));
        sTest->Put(PartNumber(group));
        return made;
    }
    static void *__fastcall Without(void *made, void *, EECPAttackSubGroup *group)
    {
        Tell(34, kAddress, PartNumber(group));
        return made;
    }
};
#define MADE_UNIT(name, with, without) \
    ReplaceBoth(t, with, "??0" name "@@QAE@PAVEEComplexUnit@@PAVEECPAttackSubGroup@@@Z", (void *)MadeUnit<with>::With); \
    ReplaceBoth(t, without, "??0" name "@@QAE@PAVEECPAttackSubGroup@@@Z", (void *)MadeUnit<without>::Without)

DIFFTEST(ComputerUnitOfGroup, "FUN_00455442")
{
    EECPAttackSubGroupUnit *(*make)(EEComplexUnit *, EECPAttackSubGroup *, S32);

    t.Function(make);
    ReplaceGame(t);
    MADE_UNIT("EECPAttackSubGroupUnit", 0x461551, 0x461673);
    MADE_UNIT("EECPASGUAirBomber", 0x406abc, 0x406afb);
    MADE_UNIT("EECPASGUAircraftCarrier", 0x406da8, 0x406de7);
    MADE_UNIT("EECPASGUAirFighter", 0x406e11, 0x406e50);
    MADE_UNIT("EECPASGUTransport", 0x40de61, 0x40dea0);
    MADE_UNIT("EECPASGUSea", 0x40ddec, 0x40de2b);
    MADE_UNIT("EECPASGUPriest", 0x409a41, 0x409a80);
    MADE_UNIT("EECPASGUMechPriest", 0x4071b1, 0x4071f0);
    MADE_UNIT("EECPASGUProphet", 0x40bb62, 0x40bbb5);
    MADE_UNIT("EECPASGUHero", 0x406ffb, 0x40703a);
    MADE_UNIT("EECPASGUMechProphet", 0x408a8c, 0x408acb);
    MADE_UNIT("EECPASGUHelicopter", 0x406f92, 0x406fd1);
    while (t.Case(500)) {
        MakeSides(t);
        void *made = make(t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[1], sParts[2], t.Random(-1, 13));

        t.Put(made != NULL);
        operator delete(made);
        ForgetSides();
    }
}

DIFFTEST(ComputerGuardsContinent, "EECPAttackCommander::FUN_00450e07")
{
    bool (EECPAttackCommander::*guard)(EEComplexUnit *);
    static Made<EECPAttackGroup> sGroups[4];
    S32 i;

    t.Function(guard);
    ReplaceGame(t);
    ReplaceBoth(t, 0x453e10, "EECPAttackGroup::FUN_00453e10", (void *)Guards);
    for (i = 0; i < 4; i++)
        sGroups[i].Clear();
    while (t.Case(20000)) {
        EECPAttackCommander *commander = sCommander;

        MakeSides(t);
        sComputer->mUnknown467 = t.OneIn(9);
        sCombat->mNextGroup = t.Random(1, 50);
        commander->mGroups.clear();
        for (i = t.Random(0, 4); i > 0; i--) {
            EECPAttackGroup *group = MakeGroup(t, sGroups[i - 1]);

            if (t.OneIn(3))
                group->mSubGroups.clear();
            commander->mGroups.push_back(group);
        }
        if (t.OneIn(3))
            sThings[0]->mUnknown1d8 = sThings[1];
        t.Put((commander->*guard)(sThings[0]));
        t.Put((U32)commander->mGroups.size());
        for (i = 0; i < (S32)commander->mGroups.size(); i++)
            t.Put(commander->mGroups[i]->mContinent);
        t.Put(sCombat->mNextGroup);
        // the new one is the last
        if (commander->mGroups.size() > 0) {
            EECPAttackGroup *last = commander->mGroups[commander->mGroups.size() - 1];

            for (i = 0; i < 4 && last != (EECPAttackGroup *)sGroups[i]; i++)
                ;
            if (i == 4) {
                t.Put(last->mNumber);
                delete last;
            }
        }
        ForgetSides();
    }
    sCommander->mGroups.clear();
    for (i = 0; i < 4; i++)
        ((EECPAttackGroup *)sGroups[i])->mSubGroups.clear();
}

DIFFTEST(ComputerReplacedUnits, "EECPAttackCommander::FUN_004514de")
{
    void (EECPAttackCommander::*change)(std::vector<EEReplacedUnit> &);
    static Made<EECPAttackGroup> sGroups[4];
    S32 i;

    t.Function(change);
    ReplaceGame(t);
    ReplaceBoth(t, 0x4570a3, "EECPAttackGroup::FUN_004570a3", (void *)Changes);
    for (i = 0; i < 4; i++) {
        sGroups[i].Clear();
        ((EECPAttackGroup *)sGroups[i])->mContinent = (U16)i;
    }
    while (t.Case(5000)) {
        std::vector<EEReplacedUnit> units;
        EECPAttackCommander *commander = sCommander;

        MakeSides(t);
        commander->mGroups.clear();
        for (i = t.Random(0, 4); i > 0; i--)
            commander->mGroups.push_back(sGroups[i - 1]);
        for (i = t.Random(0, 4); i > 0; i--) {
            EEReplacedUnit unit;

            unit.mFrom = sThings[t.Random(0, kThings - 1)];
            unit.mTo = sThings[t.Random(0, kThings - 1)];
            units.push_back(unit);
        }
        (commander->*change)(units);
        ForgetSides();
    }
    sCommander->mGroups.clear();
}

DIFFTEST(ComputerScenarioTask, "EECPCombatManager::FUN_00470160")
{
    bool (EECPCombatManager::*choose)(EECPAGTask &, bool, bool, U16);
    EEAIRectangleArea areas[3];
    EEAIArea other;
    S32 i;

    t.Function(choose);
    ReplaceGame(t);
    ReplaceBoth(t, 0x47c537, "EECPILocation::FUN_0047c537", (void *)IsPlaceOnMap);
    ReplaceBoth(t, 0x4717f0, "EECPCombatManager::FUN_004717f0", (void *)No);
    for (i = 0; i < 3; i++)
        DAT_00917bc8.mAreasByID[100 + i] = &areas[i];
    DAT_00917bc8.mAreasByID[103] = &other;
    while (t.Case(20000)) {
        EECPAGTask task;

        MakeSides(t);
        for (i = 0; i < 3; i++) {
            S32 x = t.Random(-1, kSize);
            S32 y = t.Random(-1, kSize);

            areas[i].mRectangle = Rectangle(x, y, x + t.Random(0, 3), y + t.Random(0, 3));
            areas[i].mLandCount = t.Random(0, 2);
            areas[i].mWaterCount = t.Random(0, 2);
            areas[i].mContinent = (U16)t.Random(0, kContinents - 1);
        }
        sCombat->mDefenseTasks.clear();
        for (i = t.Random(0, 4); i > 0; i--) {
            EECPAGTask one;

            one.mUnknown28 = 200 + i;
            one.mLocation.mArea = t.OneIn(4) ? 0 : t.Random(100, 104);
            one.mLocation.mTile.SetXY(t.Random(-1, kSize), t.Random(-1, kSize));
            if (t.OneIn(3))
                one.FUN_00442246(sThings[t.Random(0, kThings - 1)]);
            sCombat->mDefenseTasks.push_back(one);
        }
        bool isOnLand = t.OneIn(2);
        bool isOnWater = t.OneIn(2);

        t.Put((sCombat->*choose)(task, isOnLand, isOnWater, (U16)t.Random(0, kContinents - 1)));
        PutTask(task);
        t.Put(sPhysics->mRandom.GetSeed());
        sCombat->mDefenseTasks.clear();
        ForgetSides();
    }
    for (i = 0; i < 4; i++)
        DAT_00917bc8.mAreasByID.erase(DAT_00917bc8.mAreasByID.find(100 + i));
}

// the parts of its groups that fit: who is on the way to a flare, and who can go to one
static void __fastcall OnTheirWay(EECPAttackCommander *, void *, std::vector<EECPAttackSubGroup *> &parts,
                                  EECPCountScreen &)
{
    Tell(17, 0, 0);
    for (S32 i = Next(4); i > 0; i--)
        parts.push_back(sParts[Next(kGroups)]);
}
static void __fastcall WhoCanGo(EECPAttackCommander *, void *, std::vector<EECPAttackSubGroup *> &parts,
                                EECPGroupScreen &screen)
{
    Tell(18, screen.mIsNearWater * 2 + screen.mWithLand, screen.mWithSea * 2 + screen.mWithAir);
    for (S32 i = Next(2) == 0 ? 0 : Next(kGroups + 1); i > 0; i--)
        parts.push_back(sParts[i - 1]);
}

DIFFTEST(ComputerAnswersFlare, "EECPCombatManager::FUN_0047111d")
{
    void (EECPCombatManager::*answer)(EEPlayer *, const U2DPoint<S32> &, bool, bool, bool, bool, bool);
    static const S32 sStates[] = { 3000, 3004, 3001, 1000 };
    S32 i;
    S32 j;

    t.Function(answer);
    ReplaceGame(t);
    ReplaceBoth(t, 0x47051f, "EECPCombatManager::FUN_0047051f", (void *)MostSoldiers);
    ReplaceBoth(t, 0x4737e7, "EECPAttackCommander::FUN_004737e7", (void *)OnTheirWay);
    ReplaceBoth(t, 0x47384b, "EECPAttackCommander::FUN_0047384b", (void *)WhoCanGo);
    ReplaceBoth(t, 0x450f36, "EECPAttackCommander::FUN_00450f36", (void *)NewGroup);
    while (t.Case(40000)) {
        U2DPoint<S32> where(t.Random(-1, kSize), t.Random(-1, kSize));

        MakeSides(t);
        sComputer->mDifficulty = t.Random(0, 3);
        EEWorld::DAT_00918300.mOwnPlayer = t.Random(2, 3);
        DAT_00917bc8.mWaterTileCount = t.OneIn(2) ? 300 : t.Random(299, 400);
        for (i = 0; i < kSize * kSize; i++)
            sTiles[i]->mTerrainType = t.Random(0, 12);
        for (i = 1; i < kContinents; i++)
            for (j = t.Random(0, 3); j > 0; j--)
                sContinents[i]->mShore.push_back(U2DPoint<S32>(t.Random(-4, 14), t.Random(-4, 14)));
        for (i = 0; i < kGroups; i++) {
            sParts[i]->mState = sStates[t.Random(0, 3)];
            sParts[i]->mNextGuard = 1;
            if (t.OneIn(2))
                sParts[i]->mUnknown178.SetXY(t.Random(0, 3) * 5, t.Random(0, 3) * 5);
        }
        bool canBeNew = !t.OneIn(3);
        bool isAnswering = !t.OneIn(3);
        S32 screen = t.Random(0, 7);

        (sCombat->*answer)(sSides[2], where, canBeNew, isAnswering, (screen & 1) != 0, (screen & 2) != 0,
                           (screen & 4) != 0);
        for (i = 0; i < kGroups; i++)
            t.Put(sParts[i]->mNextGuard);
        for (i = 1; i < kContinents; i++)
            sContinents[i]->mShore.clear();
        ForgetSides();
    }
}

// whom it attacks
static bool __fastcall IsTime(EEComputerPlayer *, void *, U32) { return Next(8) != 0; }
static void __fastcall SetNextTime(EEComputerPlayer *, void *, U32 time) { Tell(19, time, 0); }
static bool __fastcall IsHuman(EEPlayer *player) { return player->mUnknown465; }
static U32 __fastcall TeamOf(EEPlayer *player) { return player->mPlayerNumber / 2; }
static Made<TechData_005bd8cf> sWonderData[2];
static Made<EETechTreeNode> sWonderNodes[2];
static EETechTreeNode *__fastcall Technology(EETechTree *, void *, S32 id)
{
    return id == 0 ? NULL : (EETechTreeNode *)sWonderNodes[id - 1];
}
static void __fastcall UnitsIn(void *, void *, const U2DRectangle<S32> &tiles, std::vector<EEComplexUnit *> &units,
                               const UnitIDLess &)
{
    Tell(20, tiles.GetLeft() * 1000 + tiles.GetTop(), tiles.GetRight() * 1000 + tiles.GetBottom());
    for (S32 i = Next(kThings + 1); i > 0; i--)
        units.push_back(sThings[Next(kThings)]);
}

DIFFTEST(ComputerAttacks, "EECPCombatManager::FUN_0046f4ff")
{
    void (EECPCombatManager::*attack)(U32);
    static Made<EECPBuildManager> sBuild;
    static Made<EECPResourceManager> sResources;
    static Made<EETechTree> sTree;
    static const S32 sChances[] = { 0, 1, 60, 100 };
    S32 i;
    S32 j;

    t.Function(attack);
    ReplaceGame(t);
    ReplaceBoth(t, 0x43121e, "EEComputerPlayer::FUN_0043121e", (void *)IsTime);
    ReplaceBoth(t, 0x43dd2f, "EEComputerPlayer::FUN_0043dd2f", (void *)SetNextTime);
    ReplaceBoth(t, 0x55701a, "EEPlayer::FUN_0055701a", (void *)TeamOf);
    ReplaceBoth(t, 0x4019a1, "EETechTree::FUN_004019a1", (void *)Technology);
    ReplaceBoth(t, 0x450f36, "EECPAttackCommander::FUN_00450f36", (void *)NewGroup);
    ReplaceBoth(t, 0x469440,
                "?FUN_00469440@?$RTSRegionTable@PAVEEComplexUnit@@@@QBEXABV?$U2DRectangle@J@@AAV?$vector@"
                "PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABUUnitIDLess@@@Z", (void *)UnitsIn);
    sPlayerFunctions.Set(0x74 / 4, (void *)IsHuman);
    sBuild.Clear();
    sResources.Clear();
    sTree.Clear();
    for (i = 0; i < 2; i++) {
        sWonderData[i].Clear();
        sWonderNodes[i].Clear();
        sWonderNodes[i]->mData = sWonderData[i];
        sWonderData[i]->mKind = i == 0 ? kTechWonder : kTechWonder + 1;
    }
    while (t.Case(60000)) {
        MakeSides(t);
        sCivilization->mBuild = sBuild;
        sCivilization->mResources = sResources;
        sComputer->mTechTree = sTree;
        sBuild->mStart.SetXY(t.OneIn(30) ? kOffTheMap : t.Random(0, 8), t.OneIn(30) ? kOffTheMap : t.Random(0, 8));
        sCombat->mUnknown60 = t.OneIn(3);
        sComputer->mComputerVsComputerAggression = t.RandomFloat(0.0f, 100.0f);
        sComputer->mAttackEnemyChance = t.OneIn(2) ? 0 : sChances[t.Random(0, 3)];
        sComputer->mAttackClaimResourceChance = t.OneIn(2) ? 0 : sChances[t.Random(0, 3)];
        for (i = 0; i < 7; i++) {
            sResources->mNeeded[i] = t.OneIn(2) ? 0 : t.Random(0, 40);
            sFiles[1]->mGatherers[i] = t.OneIn(2);
        }
        for (i = 0; i < kSides; i++) {
            EEPlayer *player = sFiles[i]->mPlayer;
            S32 x = t.Random(0, 20);
            S32 y = t.Random(0, 20);

            sComputer->mIsEnemy[i] = !t.OneIn(4);
            sComputer->mUnknowna70[i] = t.OneIn(3) ? 0 : t.Random(0, 9);
            player->mUnknown465 = t.OneIn(2);
            player->mUnknown467 = i > 1 && t.OneIn(5);
            sFiles[i]->mBounds = Rectangle(x, y, x + t.Random(0, 9), y + t.Random(0, 9));
            sFiles[i]->mUnknown80 = t.OneIn(2) ? 0 : t.Random(0, 100);
            if (i != 1)
                for (j = 0; j < 7; j++)
                    sFiles[i]->mGatherers[j] = t.Random(0, 5);
            player->mFirstUnit = NULL;
        }
        // each player's units: one of a team that's winning always has a wonder, as the original relies on it
        for (i = 0; i < kThings; i++) {
            S32 owner = i < 4 ? i + 1 : t.Random(1, 4);
            EEPlayer *player = sFiles[owner]->mPlayer;

            sThings[i]->mPlayer = player;
            sThings[i]->mNext = player->mFirstUnit;
            player->mFirstUnit = sThings[i];
            sClasses[i]->mTech = i < 4 ? 1 : t.Random(0, 2);
            if (i >= 4 && t.OneIn(4))
                sThings[i]->mComplexUnit = NULL;
        }
        (sCombat->*attack)(1234);
        t.Put(sCombat->mUnknown60);
        t.Put(sPhysics->mRandom.GetSeed());
        ForgetSides();
    }
}

// A group that is to be taken across, and the group that takes it: the first
// three units are outside, the others are its transports.
static U32 sTransportClass[0x101];
static U32 sLoads[0x101];
static U32 sGarrisons[0x101];
static Made<EEUnitGoal> sGoals[2];
static Made<EECPAttackSubGroupUnit> sUnitParts[kThings];
static U32 sTransportGroup[(sizeof(EECPASGAirTransport) + 3) / 4];

static void __fastcall ThoseOutside(EECPASGLand *, void *, std::vector<EEComplexUnit *> &units)
{
    for (S32 i = Next(7); i > 0; i--)
        units.push_back(sThings[Next(3)]);
}
static S32 __fastcall HowManyCanGo(EECPAttackSubGroup *) { return sTest->OneIn(9) ? 0 : 2; }
static void __fastcall LetIn(EEUnitClass *unitClass, void *, std::vector<EEComplexUnit *> *units, EEComplexUnit *container,
                             std::vector<EEComplexUnit *> *others)
{
    Tell(35, unitClass == container->mClass, Number(container));
    Tell(36, units->size(), others->size());
    if (Next(3) == 0 && !units->empty()) {
        others->push_back(units->back());
        units->pop_back();
    }
}
static EECPAttackSubGroup *TransportGroup() { return (EECPAttackSubGroup *)sTransportGroup; }
static void PrepareTransports(Test &t)
{
    TakeVirtuals(sLandTable, 0x826ca8)[0x200 / 4] = (U32)ThoseOutside;
    TakeVirtuals(sFlyingTable, 0x826818)[0x60 / 4] = (U32)HowManyCanGo;
    TakeVirtuals(sCarrierTable, 0x826a18);
    TakeVirtuals(sTransportClass, 0x83386c)[0xfc / 4] = (U32)LetIn;
    TakeVirtuals(sLoads, 0x831dc0);
    TakeVirtuals(sGarrisons, 0x831d20);
}
static void MakeTransports(Test &t)
{
    S32 i;

    MakeSides(t);
    memset(sTransportGroup, 0, sizeof(sTransportGroup));
    sTransportGroup[0] = (U32)(sFlyingTable + 1);
    sTransportGroup[sizeof(EECPAttackSubGroup) / 4] = (U32)(sCarrierTable + 1);
    sGoals[0].Clear();
    sGoals[1].Clear();
    *(U32 **)(EEUnitGoal *)sGoals[0] = sLoads + 1;
    *(U32 **)(EEUnitGoal *)sGoals[1] = sGarrisons + 1;
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *unit = sThings[i];

        *(U32 **)(EEUnitClass *)sClasses[i] = sTransportClass + 1;
        sClasses[i]->mField_1ac = t.Random(1, 3);
        sClasses[i]->mField_1b0 = t.Random(2, 9);
        unit->mUnknown2a4 = t.Random(1, 9);
        unit->mHitPoints = t.OneIn(6) ? 0 : t.Random(1, 9);
        unit->mUnknown33e = !t.OneIn(3);
        if (t.OneIn(4))
            unit->mUnknown1d8 = sThings[5];
        if (!t.OneIn(3))
            unit->mUnknown1ec = sGoals[t.Random(0, 1)];
        if (t.OneIn(3))
            unit->mWaypoints.push_back(EEWaypoint());
        sUnitParts[i].Clear();
        sUnitParts[i]->mUnit = unit;
    }
    for (i = 2 + t.Random(1, 3); i > 2; i--)
        TransportGroup()->mUnits.push_back(sUnitParts[i]);
    sLandPart.Clear();
    *(U32 **)(EECPASGLand *)sLandPart = sLandTable + 1;
    sLandPart->mTransport = t.OneIn(20) ? NULL : (EECPASGTransport *)(sTransportGroup + sizeof(EECPAttackSubGroup) / 4);
}
static void ForgetTransports()
{
    TransportGroup()->mUnits.clear();
    for (S32 i = 0; i < kThings; i++)
        sThings[i]->mWaypoints.clear();
    ForgetSides();
}

DIFFTEST(ComputerStandsIdle, "EECPASGLand::FUN_00448667")
{
    bool (EECPASGLand::*is)();

    t.Function(is);
    ReplaceGame(t);
    PrepareTransports(t);
    while (t.Case(60000)) {
        MakeTransports(t);
        t.Put((sLandPart->*is)());
        t.Put(sState);
        ForgetTransports();
    }
}

DIFFTEST(ComputerNoRoomFor, "EECPASGLand::FUN_00448cde")
{
    void (EECPASGLand::*find)(std::vector<EEComplexUnit *> &);

    t.Function(find);
    ReplaceGame(t);
    PrepareTransports(t);
    while (t.Case(60000)) {
        std::vector<EEComplexUnit *> units;

        MakeTransports(t);
        units.push_back(sThings[0]);
        (sLandPart->*find)(units);
        t.Put((U32)units.size());
        for (U32 i = 0; i < units.size(); i++)
            t.Put(Number(units[i]));
        t.Put(sState);
        ForgetTransports();
    }
}

// where it meets transports by air
static U32 sContinentTable[0x101];

static bool __fastcall WhereItIs(EECPASGLand *, void *, U2DPoint<S32> &tile, bool a, bool b)
{
    Tell(37, a, b);
    tile.SetXY(Next(kSize), Next(kSize));
    return Next(12) != 0;
}
static U32 sGoodTiles;              // one in so many can be used
static bool __fastcall CanBoardAt(EECPASGLand *, void *, const U2DPoint<S32> &tile)
{
    Tell(38, tile.GetX(), tile.GetY());
    return Next(sGoodTiles) == 0;
}
static U2DPoint<S32> *__fastcall TileThere(EEAIArea *area, void *, U2DPoint<S32> *tile)
{
    Tell(39, area->mID, 0);
    tile->SetXY((S32)Next(kSize + 2) - 1, Next(kSize));
    return tile;
}
static U2DPoint<S32> *__fastcall NearestThere(EEAIArea *area, void *, U2DPoint<S32> *tile, const U2DPoint<S32> &from)
{
    Tell(40, area->mID, from.GetX() * 100 + from.GetY());
    tile->SetXY(Next(kSize), Next(kSize));
    return tile;
}
static EECPIntelligencePlayerFile *__fastcall EnemysFile(EECPAttackSubGroup *)
{
    return Next(9) == 0 ? NULL : (EECPIntelligencePlayerFile *)sFiles[2];
}
static void __fastcall EnemysTown(EECPIntelligencePlayerFile *, void *, U16 continent, std::vector<EEComplexUnit *> &units)
{
    Tell(41, continent, units.size());
    for (S32 i = Next(kThings + 1); i > 0; i--)
        units.push_back(sThings[Next(kThings)]);
}
static EEAIContinent *__fastcall AnyContinent(EEAIContinentManager *, void *, S32 kind, URandom &random)
{
    Tell(42, (unsigned char)kind, &random == &sPhysics->mRandom);
    return Next(3) == 0 ? NULL : (EEAIContinent *)sContinents[1 + Next(kContinents - 1)];
}
static void PutPlace(const EECPILocation &place)
{
    Tell(place.mTile.GetX(), place.mTile.GetY(), place.mArea);
    Tell(place.mKind, place.mPlayer, 0);
}

DIFFTEST(ComputerMeetsAircraft, "EECPASGLand::FUN_0044b30d")
{
    bool (EECPASGLand::*find)();
    static Made<EECPAttackGroup> sGroup;
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    PrepareTransports(t);
    sLandTable[1 + 0x40 / 4] = (U32)WhereItIs;
    sLandTable[1 + 0x238 / 4] = (U32)CanBoardAt;
    TakeVirtuals(sContinentTable, 0x8261c0);
    sContinentTable[1 + 0x14 / 4] = (U32)NearestThere;
    sContinentTable[1 + 0x20 / 4] = (U32)TileThere;
    ReplaceBoth(t, 0x44e55f, "EECPAttackSubGroup::FUN_0044e55f", (void *)EnemysFile);
    ReplaceBoth(t, 0x47d1c0, "EECPIntelligencePlayerFile::FUN_0047d1c0", (void *)EnemysTown);
    ReplaceBoth(t, 0x426168, "EEAIContinentManager::FUN_00426168", (void *)AnyContinent);
    while (t.Case(50000)) {
        MakeTransports(t);
        sGoodTiles = t.OneIn(2) ? 3 : 60;
        for (i = 1; i < kContinents; i++) {
            *(U32 **)(EEAIContinent *)sContinents[i] = sContinentTable + 1;
            for (S32 j = t.OneIn(3) ? 0 : t.Random(1, 25); j > 0; j--)
                sContinents[i]->mShore.push_back(U2DPoint<S32>(t.Random(0, kSize - 1), t.Random(0, kSize - 1)));
        }
        for (i = 0; i < kThings; i++)
            sClasses[i]->mIndex = t.OneIn(4) ? kUnitFarm : kUnitFarm + 1;
        new (&sLandPart->mTask.mLocation) EECPILocation;
        new (&sLandPart->mMeeting) EECPILocation;
        new (&sLandPart->mUnknowne4) EECPILocation;
        sLandPart->mTask.mUnknown30 = true;
        sLandPart->mTask.mLocation.mTile.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        sLandPart->mMeeting.mTile.SetXY(t.Random(-1, kSize - 1), t.Random(0, kSize - 1));
        sLandPart->mMeeting.mPlayer = 3;
        sLandPart->mUnknowne4.mTile.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        sLandPart->mUnknowne4.mArea = 60;
        t.Put((sLandPart->*find)());
        PutPlace(sLandPart->mMeeting);
        PutPlace(sLandPart->mTask.mLocation);
        t.Put(sLandPart->mTask.mUnknown30);
        t.Put(sPhysics->mRandom.GetSeed());
        t.Put(sState);
        for (i = 1; i < kContinents; i++)
            sContinents[i]->mShore.clear();
        ForgetTransports();
    }
}

// how ships are split: those of the area with most of them, or the family 21, or half
static S32 __fastcall ByArea(EECPAttackSubGroup *group, void *, SubGroupUnitsByArea &areas, bool onlyOutside)
{
    U32 count = Next(4);

    Tell(43, onlyOutside, areas.size());
    for (S32 i = 0; i < (S32)group->mUnits.size() && count > 0; i++) {
        std::vector<EECPAttackSubGroupUnit *> *&there = areas[(U16)Next(count)];

        if (there == NULL)
            there = new std::vector<EECPAttackSubGroupUnit *>;
        there->push_back(group->mUnits[i]);
    }
    return areas.size();
}

DIFFTEST(ComputerSplitsShips, "EECPASGSea::FUN_0045bfc9")
{
    void (EECPASGSea::*split)(std::vector<EEComplexUnit *> &);
    static Made<EECPASGSea> sShips;

    t.Function(split);
    ReplaceGame(t);
    TakeVirtuals(sSeaTable, 0x826f10)[0x78 / 4] = (U32)ByArea;
    while (t.Case(40000)) {
        std::vector<EEComplexUnit *> units;
        S32 i;

        MakeSides(t);
        sShips.Clear();
        *(U32 **)(EECPASGSea *)sShips = sSeaTable + 1;
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mField_224 = t.OneIn(2) ? kFamily21 : t.Random(19, 23);
            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = sThings[i];
        }
        if (t.OneIn(4))
            for (i = 0; i < kThings; i++)
                sClasses[i]->mField_224 = 19 + t.OneIn(9);
        for (i = t.Random(0, kThings); i > 0; i--)
            sShips->mUnits.push_back(sUnitParts[i - 1]);
        (sShips->*split)(units);
        t.Put((U32)units.size());
        for (i = 0; i < (S32)units.size(); i++)
            t.Put(Number(units[i]));
        sShips->mUnits.clear();
        ForgetSides();
    }
}

// what ways cost a group that goes over land
static float Share(U32 count) { return Next(3) == 0 ? 1.0f : Next(count) / (float)count; }
static float __fastcall TowersMatter(EECPAttackSubGroup *) { return Share(8); }
static float __fastcall GunsMatter(EECPAttackSubGroup *) { return Share(9); }
static Made<EEAIPathSubSector> sSubSectors[6];
static EEAIPathSubSector *__fastcall SubSectorAt(EEAIContinentManager *, void *, U32 x, U32 y)
{
    Tell(44, x, y);
    return Next(9) == 0 ? NULL : (EEAIPathSubSector *)sSubSectors[0];
}

DIFFTEST(ComputerWayCosts, "EECPASGLand::FUN_0045b045")
{
    void (EECPASGLand::*find)(const U2DPoint<S32> &, const U2DPoint<S32> &, float *);
    static Made<EETechTree> sTree;
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    TakeVirtuals(sLandTable, 0x826ca8);
    sLandTable[1 + 0x58 / 4] = (U32)TowersMatter;
    sLandTable[1 + 0x3c / 4] = (U32)GunsMatter;
    ReplaceBoth(t, 0x42c52f, "EEAIContinentManager::FUN_0042c52f", (void *)SubSectorAt);
    sTree.Clear();
    for (i = 0; i < 6; i++)
        sSubSectors[i].Clear();
    while (t.Case(80000)) {
        float costs[16];
        U2DPoint<S32> from(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        U2DPoint<S32> to(t.Random(0, kSize - 1), t.Random(0, kSize - 1));

        MakeSides(t);
        sComputer->mTechTree = sTree;
        sTree->mCurrentEpoch = t.OneIn(4) ? 0 : t.Random(9, 13);
        sLandPart.Clear();
        *(U32 **)(EECPASGLand *)sLandPart = sLandTable + 1;
        sLandPart->mPlayer = sComputer;
        sLandPart->mUnknown248 = t.OneIn(3);
        sLandPart->mRole = t.Random(-1, 3);
        sLandPart->mPassable.mIsPassable[kPathAreaDeepWater] = t.OneIn(4);
        if (t.OneIn(3))
            to = from;
        for (i = 1; i < 6; i++) {
            sSubSectors[i]->mKind = t.OneIn(3) ? kPathAreaWall : t.Random(0, 14);
            if (!t.OneIn(3))
                sSubSectors[0]->mNeighbours.push_back(t.OneIn(9) ? NULL : (EEAIPathSubSector *)sSubSectors[i]);
        }

        bool areInForests = t.OneIn(3);

        for (i = t.Random(0, kThings) - 1; i >= 0; i--) {
            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = sThings[i];
            sUnitParts[i]->mUnknown64 = t.OneIn(9) ? 0.0f : t.RandomFloat(0.0f, 1.0f);
            sClasses[i]->mField_1e9 = t.OneIn(3);
            sClasses[i]->mField_1ea = t.OneIn(3);
            sClasses[i]->mField_3ac = areInForests || t.OneIn(2);
            sLandPart->mUnits.push_back(sUnitParts[i]);
        }
        for (i = 0; i < 16; i++)
            costs[i] = -5.0f;
        (sLandPart->*find)(from, to, costs);
        for (i = 0; i < 16; i++)
            t.Put(costs[i]);
        t.Put(sPhysics->mRandom.GetSeed());
        sSubSectors[0]->mNeighbours.clear();
        sLandPart->mUnits.clear();
        ForgetSides();
    }
}

// a shore of one of two continents
static U16 __fastcall ShipAreaAt(EEAIContinentManager *, void *, const U2DPoint<S32> &tile, S32 which)
{
    Tell(45, tile.GetX() * 100 + tile.GetY(), which);
    return (U16)(Next(2) == 0 ? 0 : Next(5));
}
static void SomeTiles(std::vector<U2DPoint<S32> > &tiles)
{
    for (S32 i = Next(3) == 0 ? 0 : Next(25); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(Next(kSize), Next(kSize)));
}
static void __fastcall ShoreOfArea(EEAIContinent *continent, void *, U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    Tell(46, continent->mID, area);
    SomeTiles(tiles);
}
static void __fastcall ShoreTo(EEAIContinent *continent, void *, U16 other, std::vector<U2DPoint<S32> > &tiles)
{
    Tell(47, continent->mID, other);
    SomeTiles(tiles);
}
static void __fastcall ShoreOfAreas(EEAIContinent *continent, void *, std::vector<U16> &areas,
                                    std::vector<U2DPoint<S32> > &tiles)
{
    Tell(48, continent->mID, areas.size());
    for (U32 i = 0; i < areas.size(); i++)
        sTest->Put(areas[i]);
    SomeTiles(tiles);
}

DIFFTEST(ComputerFindsShore, "EECPASGLand::FUN_00448943")
{
    bool (EECPASGLand::*find)(EEAIContinent *, EEAIContinent *, const U2DPoint<S32> &, U2DPoint<S32> &);
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    TakeVirtuals(sLandTable, 0x826ca8)[0x238 / 4] = (U32)CanBoardAt;
    TakeVirtuals(sContinentTable, 0x8261c0);
    sContinentTable[1 + 0x2c / 4] = (U32)ShoreTo;
    sContinentTable[1 + 0x30 / 4] = (U32)ShoreOfArea;
    sContinentTable[1 + 0x34 / 4] = (U32)ShoreOfAreas;
    ReplaceBoth(t, 0x425f9f, "EEAIContinentManager::FUN_00425f9f", (void *)ShipAreaAt);
    while (t.Case(60000)) {
        EEAIContinent *ends[2];
        U2DPoint<S32> at(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        U2DPoint<S32> found(t.Random(0, kSize - 1), t.Random(0, kSize - 1));

        MakeSides(t);
        sGoodTiles = t.OneIn(2) ? 3 : 40;
        sLandPart.Clear();
        *(U32 **)(EECPASGLand *)sLandPart = sLandTable + 1;
        for (i = 1; i < 3; i++) {
            *(U32 **)(EEAIContinent *)sContinents[i] = sContinentTable + 1;
            for (S32 j = t.Random(0, 4); j > 0; j--)
                sContinents[i]->mShipAreas.push_back((U16)t.Random(1, 6));
        }
        for (i = 0; i < 2; i++)
            ends[i] = t.OneIn(12) ? NULL : (EEAIContinent *)sContinents[t.Random(1, 2)];
        t.Put((sLandPart->*find)(ends[0], ends[1], at, found));
        t.Put(found.GetX());
        t.Put(found.GetY());
        t.Put(sState);
        for (i = 1; i < 3; i++)
            sContinents[i]->mShipAreas.clear();
        ForgetSides();
    }
}

// whether one of its ships can't take in a unit that stands beside it
static bool CanStand(const U2DPoint<S32> &tile, EEComplexUnit *unit)
{
    Tell(49, tile.GetX() * 100 + tile.GetY(), Number(unit));
    return Next(4) == 0;
}

DIFFTEST(ComputerShipsStuck, "EECPASGSeaTransport::FUN_004500dc")
{
    bool (EECPAttackSubGroup::*is)();             // of the class that's first in it
    static Made<EECPASGSeaTransport> sShips;
    static Made<EEUGLoadTransport> sLoading[2];
    S32 i;

    t.Function(is);
    ReplaceGame(t);
    PrepareTransports(t);
    Replace(t, "FUN_0062c7c8", (void *)CanStand);
    TakeVirtuals(sFloatingTable, 0x8270f8);
    while (t.Case(80000)) {
        MakeSides(t);
        sShips.Clear();
        *(U32 **)(EECPASGSeaTransport *)sShips = sFloatingTable + 1;
        for (i = 0; i < 2; i++) {
            sLoading[i].Clear();
            *(U32 **)(EEUGLoadTransport *)sLoading[i] = sLoads + 1;
            sLoading[i]->mKind = t.OneIn(5) ? kGoalLoadTransport + 1 : kGoalLoadTransport;
        }
        for (i = 0; i < kThings; i++) {
            EEComplexUnit *unit = sThings[i];

            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = unit;
            sUnitParts[i]->mUnknown82 = t.OneIn(6);
            unit->mTileX = t.OneIn(9) ? kOffTheMap : t.Random(2, 5);
            unit->mTileY = t.Random(2, 5);
            unit->mUnknown33b = t.OneIn(6);
            unit->mHitPoints = t.OneIn(6) ? t.Random(-1, 0) : t.Random(1, 9);
            if (t.OneIn(6))
                unit->mWaypoints.push_back(EEWaypoint());
            if (i < 2) {
                if (!t.OneIn(6))
                    unit->mUnknown1ec = sLoading[i];
                if (!t.OneIn(4))
                    sShips->mUnits.push_back(sUnitParts[i]);
            } else if (!t.OneIn(4))
                sLoading[t.Random(0, 1)]->mLoadableUnits.mItems.push_back(t.OneIn(9) ? NULL : unit);
        }
        t.Put((((EECPAttackSubGroup *)(EECPASGSeaTransport *)sShips)->*is)());
        t.Put(sState);
        for (i = 0; i < kThings; i++)
            sThings[i]->mWaypoints.clear();
        for (i = 0; i < 2; i++)
            sLoading[i]->mLoadableUnits.mItems.clear();
        sShips->mUnits.clear();
        ForgetSides();
    }
}

// those of a group that stand in different areas are to go apart
static Made<EECPAttackGroup> sOrdersOf;
static void PutOrders(Test &t)
{
    std::deque<EECPAGOrder> &orders = sOrdersOf->mOrders;

    t.Put((U32)orders.size());
    for (U32 i = 0; i < orders.size(); i++) {
        Tell(orders[i].mKind, orders[i].mUnknown30, orders[i].mIsSet);
        t.Put(orders[i].mSubGroup == sLandPart);
        t.Put(orders[i].mState);
    }
    orders.clear();
}
static bool __fastcall TakesNewUnits(EECPAttackSubGroup *)
{
    Tell(70, 0, 0);
    return Next(4) != 0;
}
static void __fastcall IsCountedAnew(EECPAttackSubGroup *group) { Tell(71, group->mUnits.size(), 0); }

DIFFTEST(ComputerGoesApart, "EECPASGLand::FUN_0045bd56")
{
    bool (EECPASGLand::*take)();
    S32 i;

    t.Function(take);
    ReplaceGame(t);
    TakeVirtuals(sLandTable, 0x826ca8)[0x74 / 4] = (U32)ByArea;
    sLandTable[1 + 0x180 / 4] = (U32)IsCountedAnew;
    ReplaceBoth(t, 0x45bd56, "EECPAttackSubGroup::FUN_0045bd56", (void *)TakesNewUnits);
    sOrdersOf.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        sLandPart.Clear();
        *(U32 **)(EECPASGLand *)sLandPart = sLandTable + 1;
        ((U32 *)(EECPASGLand *)sLandPart)[1] = 1000;           // references
        sLandPart->mGroup = sOrdersOf;
        for (i = t.Random(0, 4); i > 0; i--) {
            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = sThings[i];
            sLandPart->mUnits.push_back(sUnitParts[i]);
        }
        t.Put((sLandPart->*take)());
        PutOrders(t);
        t.Put(sState);
        sLandPart->mUnits.clear();
        ForgetSides();
    }
}

// units go aboard: who with whom, and what the others do
static void __fastcall GoAboard(EEUnitClass *unitClass, void *, std::vector<EEComplexUnit *> *units, EEComplexUnit *container,
                                std::vector<EEComplexUnit *> *others)
{
    Tell(72, unitClass == container->mClass, Number(container));
    for (U32 i = 0; i < units->size(); i++)
        sTest->Put(Number((*units)[i]));
    for (S32 j = Next(3); j > 0 && !units->empty(); j--) {
        others->push_back(units->back());
        units->pop_back();
    }
}
static bool __fastcall GetsGoal(EECPAttackSubGroup *, void *, EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state)
{
    Tell(73, Number(unit), isBefore * 0x10000 + state);
    sTest->Put(goal->mKind);
    if (goal->mKind == kGoalLocation) {
        EEUGLocation *there = (EEUGLocation *)goal;

        sTest->Put(there->mLocation.GetX());
        sTest->Put(there->mLocation.GetY());
        sTest->Put(there->mIsForcedMove);
    }
    return Next(4) != 0;
}
static Made<EEUGLoadTransport> sAboard;
static EEUnitGoal *__fastcall AnotherOf(EEUnitGoal *goal)
{
    Tell(74, goal == sAboard, 0);
    return sAboard;
}
static void *__fastcall IsNoGoal(EEUnitGoal *goal, void *, U32 how)
{
    Tell(75, goal->mKind, how);
    return goal;
}
static EEUGLoadTransport *__fastcall NewLoad(EEUGLoadTransport *goal, void *, EEComplexUnit *transport,
                                             std::vector<EEComplexUnit *> &units, bool isForced)
{
    Tell(76, Number(transport), isForced);
    for (U32 i = 0; i < units.size(); i++)
        sTest->Put(Number(units[i]));
    *(U32 **)goal = sLoads + 1;
    goal->mKind = kGoalLoadTransport;
    goal->mLoadableUnitRendezvousTile.SetXY(Next(kSize), Next(kSize));
    return goal;
}

DIFFTEST(ComputerGoesAboard, "EECPASGLand::FUN_0044ac8e")
{
    bool (EECPASGLand::*load)(std::vector<EEComplexUnit *> &);
    S32 i;

    t.Function(load);
    ReplaceGame(t);
    PrepareTransports(t);
    TakeVirtuals(sLandTable, 0x826ca8)[0xe4 / 4] = (U32)GetsGoal;
    TakeVirtuals(sTransportClass, 0x83386c)[0xfc / 4] = (U32)GoAboard;
    TakeVirtuals(sLoads, 0x831dc0)[0] = (U32)IsNoGoal;
    sLoads[1 + 0x10 / 4] = (U32)AnotherOf;
    ReplaceBoth(t, 0x61487f, "??0EEUGLoadTransport@@QAE@PAVEEComplexUnit@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@_N@Z",
                (void *)NewLoad);
    sOrdersOf.Clear();
    while (t.Case(60000)) {
        std::vector<EEComplexUnit *> transports;

        MakeTransports(t);
        sAboard.Clear();
        *(U32 **)(EEUGLoadTransport *)sAboard = sLoads + 1;
        sAboard->mKind = kGoalLoadTransport;
        ((U32 *)(EECPASGLand *)sLandPart)[1] = 1000;           // references
        sLandPart->mGroup = sOrdersOf;
        for (i = 0; i < kThings; i++) {
            sUnitParts[i]->mUnknown82 = t.OneIn(6);
            sThings[i]->mTileX = t.OneIn(8) ? kOffTheMap : t.Random(0, kSize - 1);
            if (i > 1 && !t.OneIn(4))
                sLandPart->mUnits.push_back(sUnitParts[i]);
        }
        for (i = t.OneIn(9) ? 0 : t.Random(1, 3); i > 0; i--)
            transports.push_back(sThings[t.Random(0, 1)]);
        t.Put((sLandPart->*load)(transports));
        t.Put(sLandPart->mUnknown240);
        PutOrders(t);
        t.Put(sState);
        sLandPart->mUnits.clear();
        ForgetTransports();
    }
}

// those that the first transport has no room for, or that no transport of the kind can take
static void MakeLeavers(Test &t)
{
    MakeTransports(t);
    for (S32 i = 0; i < kThings; i++) {
        EEComplexUnit *unit = sThings[i];

        sUnitParts[i]->mUnknown82 = t.OneIn(6);
        unit->mCurrentGoal = t.OneIn(3) ? NULL : t.OneIn(3) ? (EEUnitGoal *)sGoals[0] : unit->mUnknown1ec;
        unit->mTileX = t.OneIn(6) ? kOffTheMap : t.Random(0, kSize - 1);
        sClasses[i]->mField_1b0 = t.OneIn(5) ? 4 : 0;
        sClasses[i]->mField_1e9 = !t.OneIn(4);
        sClasses[i]->mField_1ea = !t.OneIn(4);
        if (!t.OneIn(3))
            sLandPart->mUnits.push_back(sUnitParts[i]);
    }
    if (t.OneIn(9))
        sLandPart->mUnits.clear();
}
static void PutLeavers(Test &t, const std::vector<EEComplexUnit *> &units)
{
    t.Put((U32)units.size());
    for (U32 i = 0; i < units.size(); i++)
        t.Put(Number(units[i]));
    t.Put(sState);
    sLandPart->mUnits.clear();
    ForgetTransports();
}
static S32 __fastcall HowManyGo(EECPASGLand *) { return Next(6) == 0 ? 1 : 2; }

DIFFTEST(ComputerDoesNotFit, "EECPASGLand::FUN_00447dec")
{
    bool (EECPASGLand::*find)(std::vector<EEComplexUnit *> &);

    t.Function(find);
    ReplaceGame(t);
    PrepareTransports(t);
    TakeVirtuals(sLandTable, 0x826ca8)[0x60 / 4] = (U32)HowManyGo;
    TakeVirtuals(sTransportClass, 0x83386c)[0xfc / 4] = (U32)GoAboard;
    while (t.Case(40000)) {
        std::vector<EEComplexUnit *> units;

        MakeLeavers(t);
        units.push_back(sThings[0]);
        t.Put((sLandPart->*find)(units));
        PutLeavers(t, units);
    }
}

static EEAIContinent *__fastcall ContinentWithUnit(EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(85, Number(unit), 0);
    return Next(6) == 0 ? NULL : (EEAIContinent *)sContinents[1 + Next(kContinents - 1)];
}

DIFFTEST(ComputerCannotBeCarried, "EECPASGLand::FUN_00448b9a")
{
    void (EECPASGLand::*find)(std::vector<EEComplexUnit *> &);

    t.Function(find);
    ReplaceGame(t);
    PrepareTransports(t);
    ReplaceBoth(t, 0x42c49a, "EEAIContinentManager::FUN_0042c49a", (void *)ContinentWithUnit);
    while (t.Case(40000)) {
        std::vector<EEComplexUnit *> units;

        MakeLeavers(t);
        TransportGroup()->mKind = t.OneIn(7) ? kSubGroupSea : t.OneIn(2) ? kSubGroupSeaTransport : kSubGroupAirTransport;
        units.push_back(sThings[0]);
        (sLandPart->*find)(units);
        PutLeavers(t, units);
    }
}

DIFFTEST(ComputerShipsGoApart, "EECPASGSea::FUN_0045bd56")
{
    bool (EECPASGSea::*take)();
    static Made<EECPASGSea> sShips;

    t.Function(take);
    ReplaceGame(t);
    TakeVirtuals(sFloatingTable, 0x8270f8)[0x78 / 4] = (U32)ByArea;
    sFloatingTable[1 + 0x180 / 4] = (U32)IsCountedAnew;
    ReplaceBoth(t, 0x45bd56, "EECPAttackSubGroup::FUN_0045bd56", (void *)TakesNewUnits);
    sOrdersOf.Clear();
    while (t.Case(20000)) {
        MakeSides(t);
        sShips.Clear();
        *(U32 **)(EECPASGSea *)sShips = sFloatingTable + 1;
        ((U32 *)(EECPASGSea *)sShips)[1] = 1000;               // references
        sShips->mGroup = sOrdersOf;
        for (S32 i = t.Random(0, 4); i > 0; i--) {
            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = sThings[i];
            sShips->mUnits.push_back(sUnitParts[i]);
        }
        t.Put((sShips->*take)());
        if (!sOrdersOf->mOrders.empty())
            t.Put(sOrdersOf->mOrders[0].mSubGroup == sShips);
        PutOrders(t);
        t.Put(((U32 *)(EECPASGSea *)sShips)[1]);
        t.Put(sState);
        sShips->mUnits.clear();
        ForgetSides();
    }
}

// ships put ashore whom they carry; the empty ones get out of the way
static void __fastcall IsBadPlace(EECPASGLand *group, void *, const U2DPoint<S32> &tile)
{
    Tell(86, group == sLandPart, tile.GetX() * 100 + tile.GetY());
}
static void __fastcall LooksForPlace(EEUGUnloadTransport *goal)
{
    Tell(87, Number(goal->mTransport), goal->mUnloadTile.GetX() * 100 + goal->mUnloadTile.GetY());
}
static bool __fastcall CanUnload(EEUGUnloadTransport *goal)
{
    Tell(88, Number(goal->mTransport), goal->mUnknown1c);
    return Next(2) == 0;
}
static bool __fastcall ShipGetsGoal(EECPAttackSubGroup *group, void *other, EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore,
                                    U32 state)
{
    bool isTaken = GetsGoal(group, other, unit, goal, isBefore, state);

    if (isTaken)
        delete goal;
    return isTaken;
}

DIFFTEST(ComputerShipsUnload, "EECPASGSeaTransport::FUN_00445a0f")
{
    void (EECPASGTransport::*unload)(EECPILocation &);          // of the class that's second in it
    static Made<EECPASGSeaTransport> sShips;
    S32 i;

    t.Function(unload);
    ReplaceGame(t);
    TakeVirtuals(sFloatingTable, 0x8270f8)[0xe4 / 4] = (U32)ShipGetsGoal;
    ReplaceBoth(t, 0x446bb6, "EECPASGLand::FUN_00446bb6", (void *)IsBadPlace);
    ReplaceBoth(t, 0x615cf5, "EEUGUnloadTransport::FUN_00615cf5", (void *)LooksForPlace);
    ReplaceBoth(t, 0x615cbc, "EEUGUnloadTransport::FUN_00615cbc", (void *)CanUnload);
    while (t.Case(20000)) {
        EECPILocation place;
        EECPASGSeaTransport *ships = sShips;
        EECPASGTransport *second = ships;

        MakeSides(t);
        sShips.Clear();
        *(U32 **)ships = sFloatingTable + 1;
        second->mUnknown4 = t.OneIn(3) ? NULL : (EECPASGLand *)sLandPart;
        for (i = t.Random(0, 4); i > 0; i--) {
            sUnitParts[i].Clear();
            sUnitParts[i]->mUnit = sThings[i];
            if (!t.OneIn(3))
                sThings[i]->mUnknown6c.push_back(sThings[0]);
            ships->mUnits.push_back(sUnitParts[i]);
        }
        place.mTile.SetXY(t.Random(0, 40), t.Random(0, 40));
        (second->*unload)(place);
        t.Put(second->mUnknownc);
        t.Put(sPhysics->mRandom.GetSeed());
        t.Put(sState);
        for (i = 0; i < kThings; i++) {
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
            sThings[i]->mUnknown6c.clear();
        }
        ships->mUnits.clear();
        ForgetSides();
    }
}

// aircraft: how many can fly to a place from where they are at home
static Made<EECPASGAir> sAirPart;
static Made<EEUnitClassUpgrade> sFlights[kThings];

static void MakeAircraft(Test &t)
{
    MakeSides(t);
    sAirPart.Clear();
    *(U32 **)(EECPASGAir *)sAirPart = sFlyingTable + 1;
    for (S32 i = 0; i < kThings; i++) {
        sUnitParts[i].Clear();
        sUnitParts[i]->mUnit = sThings[i];
        sUnitParts[i]->mKind = t.Random(0, 4);
        sClasses[i]->mClassType = t.OneIn(5) ? kClassHelicopterTransport : 0;
        sClasses[i]->mAmmoType = t.Random(0, 3);
        sFlights[i].Clear();
        sFlights[i]->mFlightTime = t.OneIn(5) ? 0 : t.Random(1, 20000);
        sFlights[i]->mSpeed = t.OneIn(5) ? 0.0f : t.Random(1, 40) * 0.1f;
        sThings[i]->mUpgrade = sFlights[i];
        if (t.OneIn(8))
            sThings[i]->mTileX = kOffTheMap;
        sThings[i]->mUnknown1d8 = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
        sThings[i]->mUnknown1d4 = t.OneIn(3) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
        if (!t.OneIn(4))
            sAirPart->mUnits.push_back(sUnitParts[i]);
    }
}

DIFFTEST(ComputerFliesThere, "EECPASGAir::FUN_004429fa")
{
    S32 (EECPASGAir::*count)(const EECPILocation &);

    t.Function(count);
    ReplaceGame(t);
    TakeVirtuals(sFlyingTable, 0x826610);
    while (t.Case(60000)) {
        EECPILocation place;

        MakeAircraft(t);
        place.mTile.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        t.Put((sAirPart->*count)(place));
        sAirPart->mUnits.clear();
        ForgetSides();
    }
}

DIFFTEST(ComputerPrefers, "EECPASGAir::Slot198")
{
    static float rows[64][4];
    static float *families[64];
    void (EECPASGAir::*prefer)();
    float ***table;
    S32 i;

    t.Function(prefer);
    ReplaceGame(t);
    TakeVirtuals(sFlyingTable, 0x826610);
    t.Find("DAT_008d200c", table);
    *table = families;
    for (i = 0; i < 64; i++)
        families[i] = rows[i];
    while (t.Case(60000)) {
        MakeAircraft(t);
        for (i = 0; i < 64 * 4; i++)
            rows[0][i] = (float)t.Random(-1, 2);
        for (i = 0; i < kThings; i++)
            sUnitParts[i]->mUnknown14.push_back(EECPAttackSubGroupUnitPrejudice());
        (sAirPart->*prefer)();
        for (i = 0; i < kThings; i++) {
            std::vector<EECPAttackSubGroupUnitPrejudice> &likes = sUnitParts[i]->mUnknown14;

            t.Put((U32)likes.size());
            for (U32 j = 0; j < likes.size(); j++)
                Tell(likes[j].mUnknown4, likes[j].mUnknown8, likes[j].mUnknownc);
            likes.clear();
        }
        t.Put(sPhysics->mRandom.Generate());
        sAirPart->mUnits.clear();
        ForgetSides();
    }
}

// where transports at sea come from: beside a dock, if there is one
static U32 __cdecl Docks(U32 set, U32 player, std::vector<EEUnit *> &units)
{
    Tell(80, set, player);
    for (S32 i = Next(4); i > 0; i--)
        units.push_back(sThings[Next(kThings)]);
    return units.size();
}
static bool __cdecl BesideDock(const GE3DPoint &from, EEUnitClass *unitClass, EEUnit *at, bool isForced,
                               GETransformation &location)
{
    float elements[4][4];

    Tell(81, unitClass == sThings[0]->mClass, Number(at));
    Tell(from.GetX() == 0.0f, from.GetY() == 0.0f, isForced);
    memset(elements, 0, sizeof(elements));
    elements[0][3] = Next(4000) * 0.01f - 5.0f;
    elements[1][3] = Next(4000) * 0.01f - 5.0f;
    location = GETransformation(elements);
    return Next(3) != 0;
}

DIFFTEST(ComputerShipsStart, "EECPASGSeaTransport::FUN_0045b1dc")
{
    static U32 group[(sizeof(EECPASGSeaTransport) + 3) / 4];
    U2DPoint<S32> (EECPAttackSubGroup::*find)(bool);
    EECPAttackSubGroup *ships = (EECPAttackSubGroup *)group;

    t.Function(find);
    ReplaceGame(t);
    TakeVirtuals(sFloatingTable, 0x8270f8);
    ReplaceBoth(t, 0x6363cd, "FUN_006363cd", (void *)Docks);
    ReplaceBoth(t, 0x62d91e, "FUN_0062d91e", (void *)BesideDock);
    while (t.Case(60000)) {
        MakeSides(t);
        memset(group, 0, sizeof(group));
        group[0] = (U32)(sFloatingTable + 1);
        ships->mUnknown190 = sComputer;
        ships->mUnknowne4.mTile.SetXY(t.Random(0, 30), t.Random(0, 30));
        for (S32 i = t.Random(0, 2); i > 0; i--) {
            sUnitParts[i - 1].Clear();
            sUnitParts[i - 1]->mUnit = sThings[i - 1];
            ships->mUnits.push_back(sUnitParts[i - 1]);
        }

        U2DPoint<S32> at = (ships->*find)(t.OneIn(2));

        Tell(at.GetX(), at.GetY(), ships->mUnknowne4.mTile.GetX());
        t.Put(sPhysics->mRandom.Generate());
        t.Put(sState);
        ships->mUnits.clear();
        ForgetSides();
    }
}

// what one of a group does next, by what it finds to be so
static U32 sMemberTable[0x101];
static bool __fastcall IsSo(EECPAttackSubGroupUnit *, void *, S32 condition, U32 time)
{
    Tell(82, condition, time);
    return Next(2) != 0;
}
static void __fastcall DoesNext(EECPAttackSubGroupUnit *, void *, S32 state, U32 time) { Tell(83, state, time); }

DIFFTEST(ComputerUnitDecides, "EECPAttackSubGroupUnit::FUN_004637de")
{
    static const S32 states[] = { 0, 105, 300, 301, 700, 800, 901, 905, 1, 106, 299, 302, 699, 801, 900, 904, 2000 };
    void (EECPAttackSubGroupUnit::*decide)(U32);

    t.Function(decide);
    ReplaceGame(t);
    TakeVirtuals(sMemberTable, 0x827844)[0x50 / 4] = (U32)IsSo;
    sMemberTable[1 + 0x28 / 4] = (U32)DoesNext;
    while (t.Case(60000)) {
        MakeSides(t);
        sUnitParts[0].Clear();
        *(U32 **)(EECPAttackSubGroupUnit *)sUnitParts[0] = sMemberTable + 1;
        sUnitParts[0]->mUnit = sThings[0];
        sUnitParts[0]->mState = states[t.Random(0, sizeof(states) / sizeof(states[0]) - 1)];
        sUnitParts[0]->mUnknown5c = t.Random(0, 6);
        if (t.OneIn(6))
            sThings[0]->mTileX = kOffTheMap;
        (sUnitParts[0]->*decide)(t.Random(0, 100000));
        Tell(sUnitParts[0]->mState, sUnitParts[0]->mNextUpdate, sState);
        ForgetSides();
    }
}

// whom a group sees in a rectangle: one template for each kind of group. The
// test that it's given only answers, for those of others that live.
static bool __fastcall IsWanted(const void *test, void *, EEComplexUnit *unit)
{
    Tell(84, ((S32 *)test)[3], Number(unit));
    return Next(3) != 0;
}
// player: which word of the test is whose group it is
static void FindsTargets(Test &t, U32 test, const char *name, S32 player)
{
    static Made<RTSRegionTable<EEComplexUnit *> > table;
    S32 (*find)(const U2DRectangle<S32> &, std::vector<EEComplexUnit *> &, const S32 &, bool);
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    ReplaceBoth(t, test, name, (void *)IsWanted);
    while (t.Case(20000)) {
        RTSRegion<EEComplexUnit *> regions[9];
        std::vector<EEComplexUnit *> units;
        U2DRectangle<S32> area;
        S32 what[8];

        MakeSides(t);
        memset(what, 0, sizeof(what));
        what[player] = (S32)(EEPlayer *)sSides[1];
        table->mRegions = regions;
        table->mTilesPerRegion = 3;
        table->mTilesInRegion = 9;
        table->mWidth = 3;
        table->mHeight = 3;
        sMap->mUnitRegions = table;
        for (i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.OneIn(9) ? kOffTheMap : t.Random(0, kSize - 1);
            sThings[i]->mTileY = t.Random(0, kSize - 1);
            sThings[i]->mPlayer = sSides[t.Random(1, 3)];
            sThings[i]->mHitPoints = t.Random(-1, 5);
            if (t.OneIn(3))                                     // one that is in two
                regions[t.Random(0, 8)].mUnits.push_back(sThings[i]);
            if (sThings[i]->mTileX != kOffTheMap)
                regions[sThings[i]->mTileX / 3 * 3 + sThings[i]->mTileY / 3].mUnits.push_back(sThings[i]);
        }
        area.SetLeft(t.Random(-1, 5));
        area.SetTop(t.Random(-1, 5));
        area.SetRight(t.Random(3, kSize));
        area.SetBottom(t.Random(3, kSize));
        if (t.OneIn(2))
            units.push_back(sThings[0]);
        t.Put(find(area, units, what[0], t.OneIn(2)));
        t.Put((U32)units.size());
        for (i = 0; i < (S32)units.size(); i++)
            t.Put(Number(units[i]));
        ForgetSides();
    }
}

#define FINDS_TARGETS(test, name, address, function, player) \
    DIFFTEST(test, "?FUN_00488b73@@YAJABV?$U2DRectangle@J@@AAV?$vector@PAVEEComplexUnit@@V?$allocator@PAVEEComplexUnit@@@std@@@std@@ABU" name "@@_N@Z") \
    { \
        FindsTargets(t, address, name "::" function, player); \
    }

FINDS_TARGETS(ComputerTargetsOnLand, "IsLandTarget", 0x445c85, "FUN_00445c85", 3)
FINDS_TARGETS(ComputerTargetsAtSea, "IsSeaTarget", 0x446124, "FUN_00446124", 1)
