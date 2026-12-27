// One of a computer player's soldiers: whom it attacks and from where, how it
// gets away; and whether a wall is in its group's way. What they ask is
// replaced on both sides, and answers by chance.
#include "ComputerWorld.h"

#include "../../src/ee/EEAIGraphPathGoalModifiers.h"
#include "../../src/ee/EEAIPathArea.h"
#include "../../src/ee/EEAIPathSubSector.h"
#include "../../src/ee/EEAutoPathRequest.h"
#include "../../src/ee/EEFOLocationScreen.h"
#include "../../src/ee/EEFleeFromLocationScreen.h"
#include "../../src/ee/EESelectedGroup.h"
#include "../../src/ee/EEUGLocation.h"
#include "../../src/ee/EEUnitAction.h"
#include "../../src/ee/UnitFunctions.h"

const S32 kSubSectors = 6;

static Made<EEAIPathSubSector> sSubSectors[kSubSectors];
static Made<EECPAttackSubGroupUnit> sMember;
static Made<EECPAttackSubGroup> sItsPart;
static Made<EECPAttackGroup> sItsGroup;
static Made<EECPASTargetUnit> sTargets[kThings];
static Made<EESelectedGroup> sSelection;
static Made<EEUnitAction> sActions[kThings];
static Virtuals sMemberFunctions;
static Virtuals sGroupFunctions;
static Virtuals sUnitFunctions;
static Virtuals sKindFunctions;
static Virtuals sSelectionFunctions;
static U32 sSalt;                   // for answers that don't change while a case runs
static bool sHasHoles;              // some tiles are in no subsector

static S32 SubSectorNumber(EEAIPathSubSector *subSector)
{
    return subSector == NULL ? -1 : (S32)((Made<EEAIPathSubSector> *)subSector - sSubSectors);
}
static EEAIPathSubSector *AnySubSector(U32 what)
{
    U32 number = (what * 5 + sSalt) % (kSubSectors + 1);
    if (number == kSubSectors)
        return sHasHoles ? NULL : (EEAIPathSubSector *)sSubSectors[0];
    return sSubSectors[number];
}
static EEAIPathSubSector *__fastcall SubSectorAt(const EEAIContinentManager *, void *, U32 x, U32 y)
{
    Tell(1, x, y);
    return AnySubSector(x * 3 + y);
}
static U16 __fastcall SubSectorOf(const EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(2, Number(unit), 0);
    return (U16)((Number(unit) + sSalt) % 4);
}
static bool __fastcall DidNotGetTo(EEComplexUnit *unit, void *, EEUnit *other, bool evenIfMoved)
{
    Tell(3, Number(unit), Number(other));
    sTest->Put(evenIfMoved);
    return Next(6) == 0;
}
static float __fastcall Worth(EECPAttackSubGroupUnit *, void *, EECPASTargetUnit *target)
{
    Tell(4, Number(target->mUnit), 0);
    return Next(5) * 14.0f;
}
static void __fastcall CanNotGetTo(EEComplexUnit *unit, void *, EEUnit *other) { Tell(5, Number(unit), Number(other)); }
static float __fastcall HowFar(EEComplexUnit *unit, void *, EEComplexUnit *other)
{
    Tell(6, Number(unit), Number(other));
    return Next(12) * 25.0f;
}
static bool Between(S32 what, EEUnit **between, S32 *x, S32 *y)
{
    S32 which = Next(kThings + 1);

    Tell(what, *x, *y);
    if (which < kThings)
        *between = sThings[which];
    *x = Next(9);
    *y = Next(9);
    return Next(3) != 0;
}
static bool __cdecl IsGroundBetween(EEComplexUnit *unit, EEUnit *target, EEUnit **between, S32 *x, S32 *y)
{
    Tell(7, Number(unit), Number(target));
    return Between(8, between, x, y);
}
static bool __cdecl IsGroundBetweenTiles(S32 fromX, S32 fromY, S32 toX, S32 toY, EEUnit **between, S32 *x, S32 *y)
{
    Tell(9, fromX, fromY);
    Tell(9, toX, toY);
    return Between(10, between, x, y);
}
static bool __cdecl WhereFrom(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &from, bool isEnough, S32 limit)
{
    Tell(11, Number(unit), Number(target));
    Tell(11, isEnough, limit);
    from.SetXY(Next(3) == 0 ? 0 : Next(kSize), Next(3) == 0 ? 0 : Next(kSize));
    return Next(5) != 0;
}
static bool __cdecl BesideWall(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile)
{
    Tell(12, Number(unit), Number(target));
    tile.SetXY(Next(9), Next(9));
    return Next(3) != 0;
}
static bool __fastcall IsPassableTo(EEAIPathSubSector *subSector, void *, EEAIPathSubSector *other, const Passable_0061e60c &passable)
{
    Tell(13, SubSectorNumber(subSector), SubSectorNumber(other));
    sTest->Put(passable.mIsPassable, sizeof(passable.mIsPassable));
    return Next(2) != 0;
}
static void __fastcall WhatItCanEnter(EEUnitClass *, void *, EEUnit *unit, Passable_0061e60c &passable)
{
    Tell(14, Number(unit), 0);
    passable.mIsPassable[kPathAreaLand] = Next(2) != 0;
}
static bool __fastcall IsBuilding(EEUnitClass *unitClass) { return unitClass->mField_3ae; }
static bool __fastcall IsStill(EECPAttackSubGroupUnit *) { Tell(15, 0, 0); return Next(3) == 0; }
static void __fastcall ForgetsTarget(EECPAttackSubGroupUnit *) { Tell(16, 0, 0); }
static bool __fastcall IsSelected(const EEGroup *, void *, EEComplexUnit *unit) { Tell(17, Number(unit), 0); return true; }

static void PrepareUnits(Test &t)
{
    ReplaceGame(t);
    sMemberFunctions.Fill((void *)No);
    sMemberFunctions.Set(0x08 / 4, (void *)Worth);
    sMemberFunctions.Set(0x58 / 4, (void *)IsStill);
    sGroupFunctions.Fill((void *)No);
    sUnitFunctions.Fill((void *)No);
    sKindFunctions.Fill((void *)No);
    sKindFunctions.Set(0x54 / 4, (void *)IsBuilding);
    sKindFunctions.Set(0x28 / 4, (void *)WhatItCanEnter);
    sSelectionFunctions.Fill((void *)IsSelected);
    ReplaceBoth(t, 0x42c52f, "EEAIContinentManager::FUN_0042c52f", (void *)SubSectorAt);
    ReplaceBoth(t, 0x44650d, "EEAIContinentManager::FUN_0044650d", (void *)SubSectorOf);
    ReplaceBoth(t, 0x42eae8, "EEAIPathSubSector::FUN_0042eae8", (void *)IsPassableTo);
}

// a unit in a group, with its targets
static void MakeMember(Test &t)
{
    S32 i;

    MakeSides(t);
    sSalt = t.Random(0, 1000);
    sHasHoles = true;
    for (i = 0; i < kSubSectors; i++) {
        static const U32 sKinds[] = { kPathAreaLand, kPathAreaDeepWater, kPathAreaForest, kPathAreaBuilding, kPathAreaWall, kPathAreaGate };

        sSubSectors[i].Clear();
        sSubSectors[i]->mKind = sKinds[t.Random(0, 5)];
        sSubSectors[i]->mID = (U16)(20 + i);
        sSubSectors[i]->mCenter.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        for (S32 j = 0; j < kSubSectors; j++)
            if (!t.OneIn(3))
                sSubSectors[i]->mNeighbours.push_back(sSubSectors[j]);
    }
    sItsPart.Clear();
    sGroupFunctions.Give((EECPAttackSubGroup *)sItsPart);
    sItsPart->mGroup = sItsGroup;
    sItsPart->mUnknown190 = sComputer;
    sItsGroup->mCommander = sCommander;
    sCommander->mUpdated = 0;
    for (i = 0; i < kThings; i++) {
        EEUnitClass *unitClass = sClasses[i];

        sUnitFunctions.Give((EEComplexUnit *)sThings[i]);
        sKindFunctions.Give(unitClass);
        unitClass->mField_3ae = t.OneIn(2);
        unitClass->mIsInSet9 = t.OneIn(3);
        unitClass->mAttack = t.OneIn(3);
        unitClass->mField_3b0 = t.OneIn(3);
        unitClass->mField_224 = t.OneIn(3) ? 20 : 19;
        unitClass->mMinRange = t.OneIn(2) ? 0.0f : 7.0f;
        unitClass->mShootsHigh = t.OneIn(3);
        sUpgrades[i]->mField_219 = t.OneIn(3);
        sUpgrades[i]->mRange = (float)t.Random(0, 12);
        sUpgrades[i]->mLineOfSight = (float)t.Random(0, 12);
        sThings[i]->mVelocity = t.OneIn(2) ? 0.0f : 1.0f;
        sThings[i]->mHitPoints = 5;
        sThings[i]->mUnknown250 = t.OneIn(2);
        sActions[i].Clear();
        sActions[i]->mState = t.OneIn(2) ? kStateIdle : kStateIdle + 1;
        sThings[i]->mAction = t.OneIn(9) ? NULL : (EEUnitAction *)sActions[i];
        sTargets[i].Clear();
        sTargets[i]->mUnit = sThings[i];
        if (i > 0) {
            if (t.OneIn(2))
                sItsPart->mTargets.push_back(sTargets[i]);
            if (t.OneIn(3))
                sItsPart->mLesserTargets.push_back(sTargets[i]);
        }
    }
    sMember.Clear();
    sMemberFunctions.Give((EECPAttackSubGroupUnit *)sMember);
    sMember->mGroup = sItsPart;
    sMember->mUnit = sThings[0];
}
static void ForgetMember()
{
    for (S32 i = 0; i < kSubSectors; i++)
        sSubSectors[i]->mNeighbours.clear();
    sItsPart->mTargets.clear();
    sItsPart->mLesserTargets.clear();
    ForgetSides();
}

DIFFTEST(ComputerUnitChooses, "EECPAttackSubGroupUnit::FUN_004620df")
{
    EECPASTargetUnit *(EECPAttackSubGroupUnit::*choose)(bool, U2DPoint<S32> &);

    t.Function(choose);
    PrepareUnits(t);
    ReplaceBoth(t, 0x5ec9bb, "EEComplexUnit::FUN_005ec9bb", (void *)DidNotGetTo);
    ReplaceBoth(t, 0x5e8651, "EEComplexUnit::FUN_005e8651", (void *)CanNotGetTo);
    ReplaceBoth(t, 0x406d5e, "EEComplexUnit::FUN_00406d5e", (void *)HowFar);
    ReplaceBoth(t, 0x406d8f, "EECPAttackSubGroupUnit::FUN_00406d8f", (void *)ForgetsTarget);
    ReplaceBoth(t, 0x637f5a, "FUN_00637f5a", (void *)IsGroundBetween);
    ReplaceBoth(t, 0x637d65, "FUN_00637d65", (void *)IsGroundBetweenTiles);
    ReplaceBoth(t, 0x62a522, "FUN_0062a522", (void *)WhereFrom);
    ReplaceBoth(t, 0x62d696, "FUN_0062d696", (void *)BesideWall);
    sSelectionFunctions.Give((EESelectedGroup *)sSelection);
    while (t.Case(10000)) {
        U2DPoint<S32> from(3, 4);

        MakeMember(t);
        sMember->mTarget = t.OneIn(2) ? NULL : (EEComplexUnit *)sThings[t.Random(1, kThings - 1)];
        sComputer->mUnknown9dc = t.OneIn(2) ? NULL : (EEUnit *)sThings[t.Random(0, 1)];
        sComputer->mPredictedSelection = t.OneIn(2) ? NULL : (EESelectedGroup *)sSelection;

        EECPASTargetUnit *found = (sMember->*choose)(t.OneIn(5), from);

        t.Put(found == NULL ? -1 : Number(found->mUnit));
        Tell(from.GetX(), from.GetY(), sMember->mUnknown74);
        Tell(sCommander->mUpdated, sState, 0);
        ForgetMember();
    }
}

// getting away
static Made<EECPUnitManager> sUnitsOf;

static EEAIContinent *__fastcall ContinentOf(const EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(20, Number(unit), 0);
    return sContinents[(Number(unit) + sSalt) % 2];
}
static U16 __fastcall ContinentNumberOf(const EEAIContinentManager *, void *, EEUnit *unit)
{
    Tell(21, Number(unit), 0);
    return (U16)(Number(unit) + 5);
}
static U16 __fastcall AreaAt(const EEAIContinentManager *, void *, const U2DPoint<S32> &tile, S32 which)
{
    Tell(22, tile.GetX(), tile.GetY());
    sTest->Put(which);
    return (U16)(which * 10 + Next(3));
}
static bool __cdecl WhereEffectReaches(S32 kind, EEComplexUnit *unit, U2DRectangle<S32> &area)
{
    Tell(23, kind, Number(unit));
    area = Rectangle(1, 2, 3, 4);
    return Next(4) != 0;
}
static bool __cdecl PlaceIn(const U2DRectangle<S32> &area, U2DPoint<S32> &tile, URandom &random, EEFOLocationScreenBase &screen,
                            S32 tries)
{
    EEFOLocationScreenEnsureContinentAndPathOverlay &its = (EEFOLocationScreenEnsureContinentAndPathOverlay &)screen;

    Tell(24, area.GetLeft() + 10 * area.GetTop(), area.GetRight() + 10 * area.GetBottom());
    Tell(tries, its.mContinent, its.mArea);
    Tell(its.mUnknown8, its.mUnknown9, &random == &sPhysics->mRandom);
    tile.SetXY(Next(9), Next(9));
    return Next(4) != 0;
}
static bool __fastcall IsDangerous(EEComplexUnit *unit, void *, EEComplexUnit *other, U32 *flags)
{
    Tell(25, Number(unit), Number(other));
    *flags = Next(2) * 4;
    return Next(2) != 0;
}
static void PutPoint(const GE3DPoint &point)
{
    sTest->Put(point.GetX());
    sTest->Put(point.GetY());
    sTest->Put(point.GetZ());
}
static void __fastcall Middle(EEUnit *unit, void *, GE3DPoint &location)
{
    Tell(26, Number(unit), 0);
    location = GE3DPoint(unit->mTileX + 0.5f, unit->mTileY + 0.5f, 1.0f);
}
static bool __fastcall PlaceAway(EEComplexUnit *unit, void *, const GE3DPoint &from, GE3DPoint &location, S32 tries,
                                 float leastAngle, float mostAngle, float leastDistance, float mostDistance,
                                 EEFleeFromLocationScreenBase &screen)
{
    EEFleeFromLocationScreenCheckPathAreaID &its = (EEFleeFromLocationScreenCheckPathAreaID &)screen;

    Tell(27, Number(unit), tries);
    PutPoint(from);
    PutPoint(location);
    sTest->Put(leastAngle);
    sTest->Put(mostAngle);
    sTest->Put(leastDistance);
    sTest->Put(mostDistance);
    Tell(its.mArea, its.mIsOnLand, 0);
    location = GE3DPoint(Next(9) * 0.5f, Next(9) * 0.5f, 2.0f);
    return Next(3) != 0;
}
static U2DPoint<S32> *__fastcall MiddleOfGroup(EECPAttackSubGroup *, void *, U2DPoint<S32> *tile, bool isNow)
{
    Tell(28, isNow, 0);
    if (Next(6) == 0)
        tile->SetXY(-1, 3);
    else
        tile->SetXY(Next(kSize), Next(kSize));
    return tile;
}
static bool __fastcall GetsGoal(EECPAttackSubGroup *, void *, EEComplexUnit *unit, EEUnitGoal *goal, bool isBefore, U32 state)
{
    EEUGLocation *there = (EEUGLocation *)goal;

    Tell(29, Number(unit), isBefore * 0x10000 + state);
    PutPoint(there->mLocation);
    sTest->Put(there->mIsForcedMove);
    return Next(2) != 0;
}
static void __fastcall StandsStill(EEUnitClass *, void *, EEComplexUnit *unit) { Tell(30, Number(unit), 0); }

DIFFTEST(ComputerUnitFlees, "EECPAttackSubGroupUnit::FUN_00462981")
{
    void (EECPAttackSubGroupUnit::*flee)();
    std::deque<EEComplexUnit *> shelters;

    t.Function(flee);
    PrepareUnits(t);
    sUnitFunctions.Set(0x5c / 4, (void *)Middle);
    sKindFunctions.Set(0x40 / 4, (void *)StandsStill);
    sGroupFunctions.Set(0x28 / 4, (void *)MiddleOfGroup);
    sGroupFunctions.Set(0xe4 / 4, (void *)GetsGoal);
    ReplaceBoth(t, 0x406d5e, "EEComplexUnit::FUN_00406d5e", (void *)HowFar);
    ReplaceBoth(t, 0x42c49a, "EEAIContinentManager::FUN_0042c49a", (void *)ContinentOf);
    ReplaceBoth(t, 0x41e111, "EEAIContinentManager::FUN_0041e111", (void *)ContinentNumberOf);
    ReplaceBoth(t, 0x425f9f, "EEAIContinentManager::FUN_00425f9f", (void *)AreaAt);
    ReplaceBoth(t, 0x630a21, "FUN_00630a21", (void *)WhereEffectReaches);
    ReplaceBoth(t, 0x633277, "FUN_00633277", (void *)PlaceIn);
    ReplaceBoth(t, 0x5e9131, "EEComplexUnit::FUN_005e9131", (void *)IsDangerous);
    ReplaceBoth(t, 0x5ec141, "EEComplexUnit::FUN_005ec141", (void *)PlaceAway);
    new (&sUnitsOf->mUnits) std::map<U32, std::deque<EEComplexUnit *> *>;
    sCivilization->mUnits = sUnitsOf;
    while (t.Case(10000)) {
        MakeMember(t);
        sMember->mState = t.OneIn(3) ? 300 : 901;
        if (t.OneIn(2))
            sThings[0]->mTileX = -t.Random(18, 24);             // far from its group
        sUnitsOf->mUnits.clear();
        if (!t.OneIn(5))
            sUnitsOf->mUnits[t.OneIn(8) ? 38 : 39] = &shelters;
        shelters.clear();
        for (S32 i = t.Random(0, 3); i > 0; i--)
            shelters.push_back(sThings[t.Random(1, kThings - 1)]);
        (sMember->*flee)();
        t.Put(sPhysics->mRandom.Generate());
        t.Put(sState);
        ForgetMember();
    }
}

// whether a wall is in the way of a group on land
static Made<EECPASGLand> sLand;
static Made<EEAutoPathRequest> sWayFound;
static Virtuals sWayFunctions;

static bool __fastcall IsWallAt(EECPASGLand *, void *, EEAIPathSubSector *subSector)
{
    Tell(40, SubSectorNumber(subSector), 0);
    return Next(5) == 0;
}
static bool __fastcall IsAt(EECPAttackSubGroup *, void *, U2DPoint<S32> &tile, bool withLocked, bool isNow)
{
    Tell(41, withLocked, isNow);
    tile.SetXY(Next(kSize), Next(kSize));
    return true;
}
static bool __fastcall WhatIsBetween(EEAIPathSubSector *subSector, void *, U16 id, std::vector<SubSectorPair> &between)
{
    Tell(42, SubSectorNumber(subSector), id);
    for (S32 i = Next(4); i > 0; i--) {
        EEAIPathSubSector *first = sSubSectors[Next(kSubSectors)];

        between.push_back(SubSectorPair(first, sSubSectors[Next(kSubSectors)]));
    }
    return false;
}
static EEAutoPathRequest *__fastcall AsksForWay(EECPAttackSubGroup *, void *, const U2DPoint<S32> &from, const U2DPoint<S32> &to,
                                                S32 limit, EEAIGraphPathGoalModifierBase *modifier)
{
    EEAIGPGModifierLandWallAvoider *its = (EEAIGPGModifierLandWallAvoider *)modifier;

    Tell(43, from.GetX(), from.GetY());
    Tell(to.GetX(), to.GetY(), limit);
    sTest->Put(&its->mFactors, sizeof(its->mFactors));
    Tell(its->mPlayer, its->mEnemy, its->mIsAnyContinent);
    if (Next(8) == 0)
        return NULL;
    sHasHoles = false;              // a way leads through none
    sWayFound->mIsDone = Next(8) != 0;
    for (S32 i = Next(5); i > 0; i--)
        sWayFound->mWay.push_back(U2DPoint<S32>(Next(kSize), Next(kSize)));
    return sWayFound;
}

DIFFTEST(ComputerWallInWay, "EECPASGLand::FUN_00449c96")
{
    bool (EECPASGLand::*isClear)();
    S32 i;

    t.Function(isClear);
    PrepareUnits(t);
    sGroupFunctions.Set(0x230 / 4, (void *)IsWallAt);
    sGroupFunctions.Set(0x40 / 4, (void *)IsAt);
    sGroupFunctions.Set(0x84 / 4, (void *)AsksForWay);
    sWayFunctions.Fill((void *)No);
    ReplaceBoth(t, 0x42e988, "EEAIPathSubSector::FUN_0042e988", (void *)WhatIsBetween);
    ReplaceBoth(t, 0x448564, "EECPASGLand::FUN_00448564", (void *)IsWallAt);
    while (t.Case(10000)) {
        MakeMember(t);
        for (i = 0; i < kSubSectors; i++)                       // no hole in the map, mostly
            if (t.OneIn(4))
                sSubSectors[i]->mNeighbours.clear();
        sLand.Clear();
        sGroupFunctions.Give((EECPASGLand *)sLand);
        ((U32 *)(EECPASGLand *)sLand)[1] = 1000;                // references
        sLand->mPlayer = sComputer;
        sLand->mUnknown190 = sComputer;
        sLand->mTask.mPlayer = t.OneIn(3) ? NULL : (EEPlayer *)sSides[2];
        sComputer->mUnknown465 = t.OneIn(4);
        for (i = 0; i < (S32)sizeof(sLand->mPassable.mIsPassable); i++)
            sLand->mPassable.mIsPassable[i] = t.OneIn(2);
        if (!t.OneIn(3))
            sLand->mUnknown234.SetXY(t.Random(0, kSize - 1), t.Random(0, kSize - 1));
        if (!t.OneIn(4)) {
            EECPAttackSubGroup::WayPart part;

            part.mTile.SetXY(t.Random(0, kSize + 1), t.Random(0, kSize - 1));
            sLand->mWay.push_back(part);
        }
        sLand->mReach = t.OneIn(3) ? t.Random(18, 25) : t.Random(0, 3);
        sLand->mBounds = Rectangle(t.Random(0, 4), t.Random(0, 4), t.Random(2, 8), t.Random(2, 8));
        sWayFound.Clear();
        sWayFunctions.Give((EEAutoPathRequest *)sWayFound);
        ((U32 *)(EEAutoPathRequest *)sWayFound)[1] = 1000;
        t.Put((sLand->*isClear)());
        Tell(sLand->mUnknown234.GetX(), sLand->mUnknown234.GetY(), sState);
        sLand->mWay.clear();
        sWayFound->mWay.clear();
        ForgetMember();
    }
}
