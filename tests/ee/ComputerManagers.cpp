// The computer player's managers of scouts, walls and personnel: which scout it
// has made, the lines and gates of its walls, where a transport that nobody
// asked for unloads, and what it does with its units after loading a game. The
// rest of the game is replaced on both sides, and says what it was asked.
#include "ComputerWorld.h"

#include "../../src/ee/EEAIForest.h"
#include "../../src/ee/EEAIPathGoalModifiers.h"
#include "../../src/ee/EEAutoPathRequest.h"
#include "../../src/ee/EECPExplorationManager.h"
#include "../../src/ee/EECPPersonnel.h"
#include "../../src/ee/EECPWallManager.h"
#include "../../src/ee/EEMessages.h"
#include "../../src/ee/EEPathManager.h"
#include "../../src/ee/EEUGUnloadTransport.h"

static Made<EECPPersonnel> sPersonnel;
static Made<EEUnitGoal> sGoal;

static void PutTile(const U2DPoint<S32> &tile)
{
    sTest->Put(tile.GetX());
    sTest->Put(tile.GetY());
}

// ---- the scouts ----

static void __fastcall WhatItCanMake(EEComputerPlayer *player, void *, std::map<U32, std::vector<U32> *> &classes,
                                     const EEAIFOUnitSelectionScreener &screener)
{
    Tell(50, player == (EEComputerPlayer *)sComputer, ((const EEAIFOCurrentlyBuildableUnitScreener &)screener).mPlayer == (EEComputerPlayer *)sComputer);
    for (S32 i = Next(4); i > 0; i--) {
        std::vector<U32> *some = new std::vector<U32>;

        for (S32 j = Next(5); j > 0; j--)
            some->push_back(400 + Next(kThings + 1));
        if (!classes.insert(std::make_pair(Next(9), some)).second)
            delete some;
    }
}
static U16 __fastcall LargestContinent(EEAIContinentManager *, void *, unsigned char kind)
{
    Tell(51, kind, 0);
    return 7;
}
static EECPPersonnelRequest *__fastcall AskFor(EECPPersonnel *personnel, void *, std::vector<U32> &classes,
                                               std::vector<U32> &units, U16 area)
{
    Tell(52, personnel == sPersonnel, area);
    Tell(classes.size(), units.size(), classes[0]);
    return (EECPPersonnelRequest *)classes[0];
}

DIFFTEST(ComputerScout, "EECPExplorationManager::FUN_0047ac74")
{
    void (EECPExplorationManager::*ask)(S32);
    static Made<EECPExplorationManager> sScouts;
    EEUnitClass **classes;

    t.Function(ask);
    ReplaceGame(t);
    Replace(t, "EEComputerPlayer::FUN_00430205", (void *)WhatItCanMake);
    Replace(t, "EEAIContinentManager::FUN_00425db0", (void *)LargestContinent);
    Replace(t, "EECPPersonnel::FUN_00482f68", (void *)AskFor);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sScouts.Clear();
    while (t.Case(30000)) {
        EECPExplorationManager *scouts = sScouts;
        S32 i;

        MakeSides(t);
        sCombat->mPersonnel = sPersonnel;
        scouts->mPlayer = sComputer;
        sComputer->mUpgrades.resize(500);
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mIndex = 400 + i;
            sClasses[i]->mClassType = t.OneIn(6) ? kClassNavalCitizen : kClassLandCitizen;
            sClasses[i]->mTerrain = t.Random(0, 7);
            classes[400 + i] = sClasses[i];
            sUpgrades[i]->mSpeed = t.Random(0, 5) * 0.5f;
            sComputer->mUpgrades[400 + i] = sUpgrades[i];
        }
        classes[400 + kThings] = NULL;
        (scouts->*ask)(t.Random(0, 3));
        t.Put((U32)scouts->mRequests.size());
        if (!scouts->mRequests.empty())
            t.Put((U32)scouts->mRequests.back());
        scouts->mRequests.clear();
        ForgetSides();
    }
    ((EEComputerPlayer *)sComputer)->mUpgrades.clear();
}

// ---- the walls ----

static Made<EECPWallManager> sWalls;
static Made<EECPBuildManager> sBuild;
static U32 sGround;                     // what stands where

// the same for a tile whenever it's asked
static U32 At(S32 x, S32 y, U32 count)
{
    U32 value = (x * 7919 + y * 104729 + sGround) * 1103515245;

    return (value >> 15) % count;
}
static S32 __fastcall WhichGate(EECPCivilizationManager *) { return 400; }
static bool __fastcall GatePlace(EECPWallManager *, void *, std::vector<U2DPoint<S32> > &tiles, S32 &direction, U32 &index)
{
    sTest->Put(&tiles[0], tiles.size() * sizeof(tiles[0]));
    direction = Next(4) + 1;
    index = Next(tiles.size());
    return Next(3) != 0;
}
static void __fastcall NewTown(EECPWallManager *, void *, EEComplexUnit *town) { Tell(60, Number(town), 0); }
static void __fastcall GateIsBuilt(EEMBuildGate *message)
{
    sTest->Put(&message->mPoint, sizeof(message->mPoint));
    Tell(61, message->mTechnology, message->mDirection);
    sTest->Put(message->mPlayer);
}

DIFFTEST(ComputerWallPartDone, "EECPWallManager::FUN_00498017")
{
    void (EECPWallManager::*finish)(EEComplexUnit *);
    EEUnitClass **classes;

    t.Function(finish);
    ReplaceGame(t);
    Replace(t, "EECPCivilizationManager::FUN_0046d23b", (void *)WhichGate);
    Replace(t, "EECPWallManager::FUN_00498431", (void *)GatePlace);
    Replace(t, "EECPWallManager::FUN_00497b0a", (void *)NewTown);
    Replace(t, "EEMBuildGate::Execute", (void *)GateIsBuilt);
    t.Find("EEUnitClass::DAT_009418a0", classes);
    sWalls.Clear();
    while (t.Case(20000)) {
        EECPWallManager *walls = sWalls;
        U32 i;

        MakeSides(t);
        walls->mPlayer = sComputer;
        walls->mCivilization = sCivilization;
        for (i = 0; i < kThings; i++) {
            sClasses[i]->mIsInSet9 = !t.OneIn(4);
            sClasses[i]->mUnknown61e = t.OneIn(5);
            sClasses[i]->mIndex = t.OneIn(3) ? kTownCenter : t.OneIn(2) ? kCapitol : 7;
            sClasses[i]->mTech = 90 + i;
        }
        classes[400] = t.OneIn(4) ? NULL : (EEUnitClass *)sClasses[3];
        for (i = t.OneIn(3) ? t.Random(0, 3) : 1; i > 0; i--)
            walls->mParts.push_back(sThings[i - 1]);
        walls->mFrom.SetXY(t.Random(0, 20), t.Random(0, 20));
        walls->mTo.SetXY(t.Random(0, 20), t.Random(0, 20));
        walls->mGate.SetXY(-5, -6);
        (walls->*finish)(sThings[t.OneIn(3) ? t.Random(0, 3) : 0]);
        t.Put((U32)walls->mParts.size());
        for (i = 0; i < walls->mParts.size(); i++)
            t.Put(Number(walls->mParts[i]));
        PutTile(walls->mGate);
        PutTile(walls->mFrom);
        PutTile(walls->mTo);
        for (i = 0; i < kThings; i++)
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
        walls->mParts.clear();
        ForgetSides();
    }
}

// from its end to its start, a tile more or less every time
static bool __fastcall WayBetween(EEPathManager *, void *, EEComplexUnit *unit, EEMap *map, const U2DPoint<S32> &from,
                                  const U2DPoint<S32> &to, const U2DRectangle<S32> &bounds,
                                  std::vector<U2DPoint<S32> > &way, U32 id, S32 limit,
                                  EEAIBoundedPathGoalModifierBase *modifier, std::vector<U2DPoint<S32> > *tiles)
{
    U2DPoint<S32> at(from);

    Tell(62, Number(unit), map == sMap);
    PutTile(from);
    PutTile(to);
    sTest->Put(&bounds, sizeof(bounds));
    Tell(id, limit, modifier != NULL);
    sTest->Put(tiles == NULL);
    for (S32 i = Next(6) + 2; i > 0; i--) {
        way.push_back(at);
        at.SetXY(at.GetX() + Next(3) - 1, at.GetY() + Next(3) - 1);
    }
    return true;
}
static bool __fastcall HasWallNear(EECPWallManager *, void *, const std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put(tiles.empty() ? 0 : &tiles[0], tiles.size() * sizeof(tiles[0]));
    return Next(7) == 0;
}
static RTSTile *__fastcall TileOrNone(EEMap *, void *, U32 x, U32 y)
{
    return At(x, y, 12) == 0 ? NULL : (RTSTile *)sTiles[0];
}
static EEAIForest *__fastcall ForestOrNone(EEAIContinentManager *, void *, const U2DPoint<S32> &tile)
{
    return At(tile.GetX(), tile.GetY(), 12) == 1 ? (EEAIForest *)1 : NULL;
}
static EEAIContinent *__fastcall ContinentWithTile(EEAIContinentManager *, void *, U32 x, U32 y)
{
    U32 what = At(x, y, 12);

    return sContinents[what == 2 ? 1 : what == 3 ? 2 : 3];
}
static bool __fastcall IsLineGood(EECPWallManager *, void *, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                  bool isNearAreas, bool isAnywhere)
{
    PutTile(from);
    PutTile(to);
    Tell(63, isNearAreas, isAnywhere);
    return Next(8) != 0;
}
static bool __fastcall IsNearGate(EECPBuildManager *build, void *, S32 x, S32 y, float distance)
{
    Tell(64, x, y);
    sTest->Put(distance);
    return build != sBuild || Next(12) == 0;
}
static bool __fastcall IsNearOther(EECPBuildManager *build, void *, S32 x, S32 y, float distance)
{
    Tell(65, x, y);
    sTest->Put(distance);
    return build != sBuild || Next(60) == 0;
}
static bool IsFlat(const std::vector<U2DPoint<S32> > &tiles)
{
    sTest->Put(&tiles[0], tiles.size() * sizeof(tiles[0]));
    return Next(12) == 0;
}
static S32 WhatStandsThere(const std::vector<U2DPoint<S32> > &tiles, std::vector<EEUnit *> &units)
{
    Tell(66, tiles.size(), units.size());
    units.clear();
    if (Next(6) == 0)
        units.push_back(sThings[2]);
    return units.size();
}
static bool __fastcall TakesLine(EECPWallManager *, void *, std::vector<WallLine> &lines, U2DPoint<S32> &from,
                                 U2DPoint<S32> &to)
{
    sTest->Put(&lines[0], lines.size() * sizeof(lines[0]));
    from.SetXY(3, 4);
    to.SetXY(5, 6);
    return Next(2) == 0;
}

// a row of DAT_008cf6d8: which part of the way, and how long the lines are
struct Attempt {
    float mFrom;
    float mTo;
    S32 mLength;
};

DIFFTEST(ComputerWallLine, "EECPWallManager::FUN_004985c9")
{
    bool (EECPWallManager::*look)();
    static Made<EEAutoPathRequest> sRequest;
    Attempt *attempts;

    t.Function(look);
    ReplaceGame(t);
    Replace(t, "EEPathManager::FUN_004a189c", (void *)WayBetween);
    Replace(t, "EECPWallManager::FUN_004978ee", (void *)HasWallNear);
    Replace(t, "EEMap::FUN_004039ac", (void *)TileOrNone);
    Replace(t, "EEAIContinentManager::FUN_00425cc3", (void *)ForestOrNone);
    Replace(t, "EEAIContinentManager::FUN_0041c537", (void *)ContinentWithTile);
    Replace(t, "EECPWallManager::FUN_00497dc7", (void *)IsLineGood);
    Replace(t, "EECPBuildManager::FUN_00465468", (void *)IsNearGate);
    Replace(t, "EECPBuildManager::FUN_004655a4", (void *)IsNearOther);
    Replace(t, "FUN_006036c7", (void *)IsFlat);
    Replace(t, "FUN_0063646b", (void *)WhatStandsThere);
    Replace(t, "EECPWallManager::FUN_004993da", (void *)TakesLine);
    t.Find("DAT_008cf6d8", attempts);
    sWalls.Clear();
    sRequest.Clear();
    while (t.Case(6000)) {
        EECPWallManager *walls = sWalls;
        EEAutoPathRequest *request = sRequest;
        U32 i;

        MakeSides(t);
        sGround = t.Random(0, 1000000);
        sContinents[1]->mKind = kContinentCliff;
        sContinents[2]->mKind = kContinentWater;
        sContinents[3]->mKind = kContinentLand;
        sCivilization->mBuild = sBuild;
        walls->mCivilization = sCivilization;
        walls->mRequest = request;
        walls->mTown = sThings[0];
        walls->mEnemysTown = sThings[1];
        walls->mAttempt = t.Random(0, 8);
        attempts[walls->mAttempt].mFrom = t.Random(0, 4) * 0.1f;
        attempts[walls->mAttempt].mTo = t.Random(3, 7) * 0.1f;
        attempts[walls->mAttempt].mLength = t.Random(8, 45);
        for (i = t.Random(3, 6); i > 0; i--)
            request->mWay.push_back(U2DPoint<S32>(t.Random(0, 60), t.Random(0, 60)));
        if (t.OneIn(3))
            walls->mLines.push_back(WallLine(U2DPoint<S32>(1, 2), U2DPoint<S32>(3, 4)));
        walls->mFrom.SetXY(-1, -1);
        walls->mTo.SetXY(-1, -1);
        t.Put((walls->*look)());
        PutTile(walls->mFrom);
        PutTile(walls->mTo);
        t.Put((U32)walls->mWay.size());
        t.Put(&walls->mWay[0], walls->mWay.size() * sizeof(walls->mWay[0]));
        t.Put((U32)walls->mLines.size());
        for (i = 0; i < walls->mLines.size(); i++) {
            PutTile(walls->mLines[i].mFrom);
            PutTile(walls->mLines[i].mTo);
        }
        t.Put(sState);
        walls->mWay.clear();
        walls->mLines.clear();
        request->mWay.clear();
        ForgetSides();
    }
}

// ---- a place for an antiaircraft gun ----

static Made<EETechTree> sTree;
static Made<EETechTreeNode> sTechs[2];
static Made<TechData_005bd8cf> sTechData[2];
static U32 sLuck;                       // one place in so many will do

static void __cdecl UnitsOfSet(U32 set, U32 player, std::vector<EEUnit *> &units)
{
    Tell(90, set, player);
    for (S32 i = Next(4); i > 0; i--)
        units.push_back(sThings[Next(kThings)]);
}
static S32 __fastcall WhichGun(EECPCivilizationManager *) { return 401; }
static bool __fastcall IsDefended(EECPBuildManager *, void *, S32 x, S32 y)
{
    Tell(91, x, y);
    return Next(3) == 0;
}
static bool __fastcall HasRoom(EECPBuildManager *, void *, const U2DPoint<S32> &tile, S32 size, U2DPoint<S32> &place)
{
    PutTile(tile);
    sTest->Put(size);
    place.SetXY(tile.GetX() + 100, size);
    return Next(sLuck) == 0;
}
static EETechTreeNode *__fastcall NodeOf(EETechTree *, void *, S32 technology)
{
    return technology == 0 ? NULL : (EETechTreeNode *)sTechs[technology - 1];
}
static bool __fastcall IsBuilding(EEUnitClass *unitClass) { return unitClass->mClassType == 6; }

DIFFTEST(ComputerGunPlace, "EECPBuildManager::FUN_004665a0")
{
    bool (EECPBuildManager::*find)(U2DPoint<S32> &);
    S32 i;

    t.Function(find);
    ReplaceGame(t);
    Replace(t, "FUN_006363cd", (void *)UnitsOfSet);
    Replace(t, "EECPCivilizationManager::FUN_0046d1dd", (void *)WhichGun);
    Replace(t, "EECPBuildManager::FUN_00465185", (void *)IsDefended);
    Replace(t, "EECPBuildManager::FUN_0046646b", (void *)HasRoom);
    ReplaceBoth(t, 0x4019a1, "EETechTree::FUN_004019a1", (void *)NodeOf);
    sClassFunctions.Set(0x54 / 4, (void *)IsBuilding);
    for (i = 0; i < 2; i++) {
        sTechs[i].Clear();
        sTechData[i].Clear();
        sTechs[i]->mData = sTechData[i];
        sTechData[i]->mKind = i == 0 ? kTechWonder : kTechWonder + 1;
    }
    while (t.Case(20000)) {
        U2DPoint<S32> place(-1, -2);

        MakeSides(t);
        sLuck = t.OneIn(2) ? 40 : 6;
        sMap->mSize = t.OneIn(2) ? 40 : 200;
        sBuild.Clear();
        sBuild->mPlayer = sComputer;
        sBuild->mCivilization = sCivilization;
        sComputer->mTechTree = sTree;
        sComputer->mUpgrades.resize(500);
        sComputer->mUpgrades[401] = sUpgrades[0];
        sUpgrades[0]->mRange = t.Random(1, 30) * 0.5f;
        for (i = 0; i < kThings; i++) {
            sThings[i]->mTileX = t.Random(0, 39);
            sThings[i]->mTileY = t.Random(0, 39);
            sThings[i]->mNext = i + 1 < kThings ? (EEComplexUnit *)sThings[i + 1] : NULL;
            sClasses[i]->mClassType = t.OneIn(5) ? 7 : 6;
            sClasses[i]->mIndex = t.OneIn(8) ? kAntiAirGun : t.OneIn(8) ? kAntiAirMissile : 7;
            sClasses[i]->mIsInSet9 = t.OneIn(8);
            sClasses[i]->mTech = t.OneIn(4) ? 1 : t.OneIn(3) ? 0 : 2;
        }
        sComputer->mFirstUnit = t.OneIn(8) ? NULL : (EEComplexUnit *)sThings[t.Random(0, 3)];
        t.Put((((EECPBuildManager *)sBuild)->*find)(place));
        PutTile(place);
        t.Put(sState);
        ForgetSides();
    }
    ((EEComputerPlayer *)sComputer)->mUpgrades.clear();
}

// ---- the personnel ----

static EEAIContinent *__fastcall WhereItIs(EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(70, Number(unit), 0);
    return Next(8) == 0 ? NULL : (EEAIContinent *)sContinents[1 + Next(4)];
}
static EEAIArea *__fastcall AnyLand(EEAIContinentManager *, void *, unsigned char kind, URandom &random)
{
    Tell(71, kind, random.GetSeed());
    return Next(5) == 0 ? NULL : (EEAIContinent *)sContinents[1 + Next(4)];
}
static void __fastcall NextTo(EEAIContinentManager *, void *, std::vector<U16> &continents, U16 continent)
{
    Tell(72, continent, continents.size());
    for (S32 i = Next(5); i > 0; i--)
        continents.push_back((U16)Next(kContinents + 1));
}
static EEAIContinent *__fastcall ByNumber(EEAIContinentManager *, void *, U16 number)
{
    Tell(73, number, 0);
    return number == 0 || number >= kContinents ? NULL : (EEAIContinent *)sContinents[number];
}
static U16 __fastcall AreaOfTile(EEAIContinentManager *, void *, const U2DPoint<S32> &tile, S32 which)
{
    PutTile(tile);
    sTest->Put(which);
    return 17;
}
static void __fastcall ShoreTiles(EEAIContinent *continent, void *, U16 area, std::vector<U2DPoint<S32> > &tiles)
{
    Tell(74, continent->mNumber, area);
    for (S32 i = Next(3) == 0 ? Next(40) : Next(5); i > 0; i--)
        tiles.push_back(U2DPoint<S32>(i, Next(30)));
}
static void __fastcall FindsPlace(EEUGUnloadTransport *unload)
{
    PutTile(unload->mUnloadTile);
    sTest->Put(unload->mUnloadRangeSquared);
}
static bool __fastcall CanUnload(EEUGUnloadTransport *) { return Next(12) == 0; }
static void __fastcall GetsUnload(EEComplexUnit *unit, void *, EEUnitGoal *goal, bool isFirst, U32 queue)
{
    EEUGUnloadTransport *unload = (EEUGUnloadTransport *)goal;

    Tell(75, Number(unit), isFirst);
    Tell(queue, Number(unload->mTransport), unload->mUnknown1c);
    PutTile(unload->mUnloadTile);
    delete goal;
    unit->mCurrentGoal = Next(2) == 0 ? NULL : (EEUnitGoal *)sGoal;
}
static void __fastcall GetsState(EEComplexUnit *unit, void *, S32 state) { Tell(76, Number(unit), state); }
static void __fastcall EntersState(EEUnitClass *unitClass, void *, EEComplexUnit *unit)
{
    Tell(77, unitClass == unit->mClass, Number(unit));
}
static void __fastcall HasGoal(EEPlayer *player, void *, EEComplexUnit *unit) { Tell(78, player == sComputer, Number(unit)); }

DIFFTEST(ComputerLeftTransport, "EECPPersonnel::FUN_00483d97")
{
    void (EECPPersonnel::*unload)(EEComplexUnit *);
    static const S32 sCarriers[] = { kClassLandTransport, kClassHelicopterTransport, kClassNavalTransport, kClassFortress };
    static const unsigned char sTerrains[] = { kUnitInAir, kUnitOnWater, kUnitOnWater, 2 };

    t.Function(unload);
    ReplaceGame(t);
    Replace(t, "EEAIContinentManager::FUN_0042c49a", (void *)WhereItIs);
    Replace(t, "EEAIContinentManager::FUN_00426168", (void *)AnyLand);
    Replace(t, "EEAIContinentManager::FUN_0042559f", (void *)NextTo);
    Replace(t, "EEAIContinentManager::FUN_0042c48a", (void *)ByNumber);
    Replace(t, "EEAIContinentManager::FUN_00425f9f", (void *)AreaOfTile);
    Replace(t, "EEUGUnloadTransport::FUN_00615cf5", (void *)FindsPlace);
    Replace(t, "EEUGUnloadTransport::FUN_00615cbc", (void *)CanUnload);
    Replace(t, "EEComplexUnit::FUN_005f05bd", (void *)GetsUnload);
    Replace(t, "EEComplexUnit::FUN_005efcf0", (void *)GetsState);
    Replace(t, "EEPlayer::FUN_005553de", (void *)HasGoal);
    sClassFunctions.Set(0x74 / 4, (void *)EntersState);
    sContinentFunctions.Copy("EEAIContinent::vftable", 14);
    sContinentFunctions.Set(8, (void *)AnyTile);
    sContinentFunctions.Set(12, (void *)ShoreTiles);
    while (t.Case(30000)) {
        EEComplexUnit *unit = sThings[0];

        MakeSides(t);
        ((EECPPersonnel *)sPersonnel)->mPlayer = sComputer;
        unit->mHitPoints = t.OneIn(9) ? t.Random(-1, 0) : t.Random(1, 9);
        unit->mUnknown33b = t.OneIn(10);
        if (t.OneIn(10))
            unit->mTileX = -10000;
        sClasses[0]->mClassType = t.OneIn(10) ? kClassLandCitizen : sCarriers[t.Random(0, 3)];
        sClasses[0]->mTerrain = sTerrains[t.Random(0, 3)];
        sClasses[0]->mField_3a8 = t.Random(1, 9) * 0.5f;
        unit->mUnknown6c.clear();
        if (!t.OneIn(8))
            unit->mUnknown6c.push_back(sThings[1]);
        ((EEUnitGoal *)sGoal)->mKind = t.OneIn(2) ? kGoalLocation : kGoalUnloadTransport;
        unit->mUnknown1ec = t.OneIn(3) ? (EEUnitGoal *)sGoal : NULL;
        (((EECPPersonnel *)sPersonnel)->*unload)(unit);
        t.Put(((U32 *)unit)[1]);
        t.Put(sPhysics->mRandom.GetSeed());
        t.Put(sState);
        unit->mUnknown6c.clear();
        ForgetSides();
    }
}

static const S32 kRequests = 3;
static Made<EECPPersonnelRequest> sRequests[kRequests];

static RTSUnit *__fastcall UnitByID(RTSWorld *, void *, U32 id)
{
    Tell(80, id, 0);
    return id < 5000 || id >= 5000 + kThings ? NULL : (EEComplexUnit *)sThings[id - 5000];
}
static S32 RequestNumber(EECPPersonnelRequest *request)
{
    return (S32)((Made<EECPPersonnelRequest> *)request - sRequests);
}
static S32 __fastcall RequestLoaded(EECPPersonnelRequest *request, void *, U32 major, U32 minor)
{
    Tell(81, RequestNumber(request), major);
    sTest->Put(minor);
    return Next(9);
}
static float __fastcall RequestPart(EECPPersonnelRequest *request)
{
    Tell(82, RequestNumber(request), request->mUnits.size());
    return 0.0f;
}

DIFFTEST(ComputerPersonnelLoaded, "EECPPersonnel::FUN_0048379f")
{
    typedef std::multimap<U32, EEComplexUnit *> Units;
    typedef std::map<S32, EECPPersonnelRequest *> Requests;
    S32 (EECPPersonnel::*finish)(U32, U32);
    static Virtuals sUnitFunctions;
    static Virtuals sRequestFunctions;

    t.Function(finish);
    ReplaceGame(t);
    Replace(t, "RTSWorld::FUN_0053b889", (void *)UnitByID);
    Replace(t, "EECPPersonnelRequest::FUN_00484d5a", (void *)RequestPart);
    sUnitFunctions.Copy("EEComplexUnit::vftable", 60);
    sRequestFunctions.Fill((void *)RequestLoaded);
    for (S32 r = 0; r < kRequests; r++)
        sRequests[r].Clear();
    while (t.Case(20000)) {
        EECPPersonnel *personnel = sPersonnel;
        Units units;
        Requests requests;
        S32 i;

        MakeSides(t);
        personnel->mPlayer = sComputer;
        new (&personnel->mUnits) Units;
        new (&personnel->mRequests) Requests;
        for (i = 0; i < kThings; i++)
            sUnitFunctions.Give((EEComplexUnit *)sThings[i]);
        for (i = t.Random(0, 9); i > 0; i--)
            personnel->mUnits.insert(Units::value_type(t.Random(1, 4), (EEComplexUnit *)(5000 + t.Random(0, kThings))));
        for (i = 0; i < kRequests; i++) {
            EECPPersonnelRequest *request = sRequests[i];

            sRequestFunctions.Give(request);
            request->mUnits.clear();
            for (S32 j = t.Random(0, 5); j > 0; j--) {
                EECPPersonnelRequest::Unit one;

                one.mUnit = t.OneIn(4) ? NULL : (EEComplexUnit *)sThings[t.Random(0, kThings - 1)];
                one.mUnitClass = 30 + j;
                one.mUnitID = j;
                request->mUnits.push_back(one);
            }
            if (!t.OneIn(4))
                personnel->mRequests.insert(Requests::value_type(t.Random(1, 50), request));
        }
        t.Put((personnel->*finish)(1, 44));
        t.Put((U32)personnel->mUnits.size());
        for (Units::iterator at = personnel->mUnits.begin(); at != personnel->mUnits.end(); ++at)
            Tell(83, (*at).first, Number((*at).second));
        for (i = 0; i < kThings; i++)
            t.Put(((U32 *)(EEComplexUnit *)sThings[i])[1]);
        for (i = 0; i < kRequests; i++) {
            EECPPersonnelRequest *request = sRequests[i];

            for (U32 j = 0; j < request->mUnits.size(); j++)
                Tell(Number(request->mUnits[j].mUnit), request->mUnits[j].mUnitClass, request->mUnits[j].mUnitID);
            request->mUnits.clear();
        }
        personnel->mUnits.~Units();
        personnel->mRequests.~Requests();
        ForgetSides();
    }
}
