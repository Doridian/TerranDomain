// Whom a unit goes after by itself: the search of an area, with all that it asks
// answered here, mostly so that a unit will do.
#include "../difftest/Difftest.h"

#include "Replace.h"
#include "SmallWorld.h"
#include "Watch.h"

#include "../../src/ee/DbAIUnitTargeting.h"
#include "../../src/ee/EEFOFindNewTarget.h"
#include "../../src/ee/EETechTree.h"
#include "../../src/ee/EEUGAttackUnit.h"
#include "../../src/ee/RTSRegionTable.h"
#include "../../src/ee/TargetSearch.h"
#include "../../src/ee/UnitFunctions.h"

static const S32 kRegions = 9;
static Made<RTSRegionTable<EEComplexUnit *> > sTable;
static Made<EEUGAttackUnit> sAttacks[kThings];
static Virtuals sUnitTable;
static Virtuals sClassTable;
static AIUnitTargeting_008cfa28 sRows[3];
static AIUnitTargeting_008cfa28 *sRowPointers[3] = { &sRows[0], &sRows[1], &sRows[2] };
static float sFamilies[2][2];
static float *sFamilyPointers[2] = { sFamilies[0], sFamilies[1] };

static void NoteUnits(const char *name, void *first, void *second)
{
    sTest->Put(name);
    PutThing(*sTest, first);
    PutThing(*sTest, second);
}

static U32 Mostly(bool usual) { return sTest->OneIn(10) == usual ? 0xcdcdcd00 : 0xcdcdcd01; }

static double __cdecl HowFar(EEComplexUnit *unit, EEUnit *target, float x, float y)
{
    NoteUnits("how far", unit, target);
    sTest->Put(x);
    sTest->Put(y);
    // often the same, often at a limit
    return sTest->Random(0, 12) * 4.0f;
}

static U32 __cdecl IsWildOne(EEUnit *target, EEUnit *unit)
{
    NoteUnits("nature", target, unit);
    return Mostly(true);
}

static U32 __cdecl MayAttackClass(EEUnit *unit, EEUnitClass *unitClass)
{
    NoteUnits("class", unit, NULL);
    sTest->Put(unitClass->mIndex);
    return Mostly(true);
}

static U32 __cdecl IsSeen(EEUnit *unit, EEPlayer *player, bool flag)
{
    NoteUnits("seen", unit, NULL);
    sTest->Put(player->mPlayerNumber);
    sTest->Put(flag);
    return Mostly(true);
}

static U32 __cdecl CanConvert(EEComplexUnit *priest, EEComplexUnit *target)
{
    NoteUnits("convert", priest, target);
    return Mostly(false);
}

static U32 __cdecl IsBetween(EEComplexUnit *unit, EEUnit *target, EEUnit **between, S32 *x, S32 *y)
{
    NoteUnits("between", unit, target);
    sTest->Put(*x);
    sTest->Put(*y);
    *between = unit;
    *x = 1;
    *y = 2;
    return Mostly(false);
}

static U32 __cdecl HasWay(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile)
{
    NoteUnits("way", unit, target);
    sTest->Put(&tile, 8);
    return Mostly(true);
}

static void __fastcall CantReach(EEComplexUnit *unit, int, EEUnit *target) { NoteUnits("can't", unit, target); }

static U32 __fastcall WasOutOfReach(EEComplexUnit *unit, int, EEUnit *target, bool evenIfMoved)
{
    NoteUnits("reach", unit, target);
    sTest->Put(evenIfMoved);
    return Mostly(false);
}

static U32 __fastcall IsUnitGone(EEUnit *unit)
{
    NoteUnits("gone", unit, NULL);
    return Mostly(false);
}

static U32 __fastcall IsPassable(EEUnitClass *unitClass, int, EEUnit *unit)
{
    NoteUnits("class' answer", unit, NULL);
    return Mostly(false);
}

static U32 __fastcall CanBeHurt(EEUnitClass *unitClass)
{
    sTest->Put("hurt");
    return Mostly(true);
}

static double __fastcall Damage(void *, int, S32 family, EEUnitClass *target, U32 player, U32 otherPlayer)
{
    sTest->Put("damage");
    sTest->Put(family);
    sTest->Put(target->mIndex);
    sTest->Put(player);
    sTest->Put(otherPlayer);
    return sTest->OneIn(10) ? 0.0f : sTest->RandomFloat(-0.1f, 3.0f);
}

static void MakeSearch(Test &t)
{
    AIUnitTargeting_008cfa28 ***rows;
    float ***families;

    sTest = &t;
    t.Find("DAT_008cfa28", rows);
    t.Find("DAT_008d200c", families);
    *rows = sRowPointers;
    *families = sFamilyPointers;
    Replace(t, "FUN_00633541", (void *)HowFar);
    Replace(t, "FUN_0062d611", (void *)IsWildOne);
    Replace(t, "FUN_006319bc", (void *)MayAttackClass);
    Replace(t, "FUN_00631b64", (void *)IsSeen);
    Replace(t, "FUN_0062d65d", (void *)CanConvert);
    Replace(t, "FUN_0062d696", (void *)HasWay);
    Replace(t, "FUN_00637f5a", (void *)IsBetween);
    Replace(t, "EEComplexUnit::FUN_005e8651", (void *)CantReach);
    Replace(t, "EEComplexUnit::FUN_005ec9bb", (void *)WasOutOfReach);
    Replace(t, "Class_00917de0::FUN_004d5f2c", (void *)Damage);
    sUnitTable.Copy("EEComplexUnit::vftable", 64);
    sUnitTable.Set(22, (void *)IsUnitGone);
    sClassTable.Copy("EEUnitClass::vftable", 80);
    sClassTable.Set(22, (void *)IsPassable);
    sClassTable.Set(26, (void *)CanBeHurt);
}

static void PlaceUnits(Test &t, RTSRegion<EEComplexUnit *> *regions)
{
    static const S32 sTypes[] = { 5, 13, 14, 26, 2 };
    S32 i;

    MakeWorld(t);
    sPhysics->mUnknownb0 = t.Random(0, 1000);
    sTable->mRegions = regions;
    sTable->mTilesPerRegion = 3;
    sTable->mTilesInRegion = 9;
    sTable->mWidth = 3;
    sTable->mHeight = 3;
    sMap->mUnitRegions = sTable;
    for (i = 0; i < 3; i++) {
        S32 *fields = &sRows[i].mField_6c;
        for (S32 j = 0; j < 10; j++)
            fields[j] = t.Random(-3, 20);
        sRows[i].mField_80 = t.OneIn(4) ? 7 : 1;
        sRows[i].mField_9c = t.OneIn(2) ? 1000 : t.Random(0, 60);
        for (S32 k = 0; k < 3; k++)
            sPlayers[i]->mIsEnemy[k] = !t.OneIn(8);
    }
    for (i = 0; i < 4; i++)
        sFamilies[i / 2][i % 2] = t.OneIn(4) ? 0.0f : 1.0f;
    for (i = 0; i < kThings; i++) {
        EEComplexUnit *thing = sThings[i];
        float x = t.RandomFloat(0.0f, kSize - 0.01f);
        float y = t.RandomFloat(0.0f, kSize - 0.01f);
        GETransformation &location = const_cast<GETransformation &>(thing->GetLocation());

        location.MakeIdentity();
        location.SetPosition(x, y, t.RandomFloat(0.0f, 3.0f));
        sUnitTable.Give(thing);
        sClassTable.Give((EEUnitClass *)sClasses[i]);
        thing->mTileX = (S32)x;
        thing->mTileY = (S32)y;
        thing->mPlayer = sPlayers[i == 0 ? 1 : t.OneIn(8) ? 1 : t.OneIn(3) ? 0 : 2];
        thing->mHitPoints = t.OneIn(10) ? 0 : 5;
        thing->mUnknown33b = t.OneIn(12);
        thing->mComplexUnit = thing;
        ((U32 *)thing)[0xb0 / 4] = t.OneIn(2) ? 3 : 0;          // how many it didn't get to
        thing->mCurrentGoal = NULL;
        if (t.OneIn(2)) {
            sAttacks[i].Clear();
            *(void **)(EEUGAttackUnit *)sAttacks[i] = Original(t.OneIn(4) ? "EEUGGather::vftable" : "EEUGAttackUnit::vftable");
            sAttacks[i]->mTargetUnit = sThings[t.OneIn(2) ? 0 : t.Random(0, kThings - 1)];
            thing->mCurrentGoal = sAttacks[i];
        }
        sClasses[i]->mClassType = sTypes[t.Random(0, 4)];
        sClasses[i]->mIndex = t.OneIn(8) ? 7 : 42;
        sClasses[i]->mField_194 = t.OneIn(3) ? 2 : 1;
        sClasses[i]->mAmmoType = t.Random(0, 1);
        sClasses[i]->mFamily = t.Random(0, 1);
        sClasses[i]->mIsInSet9 = t.OneIn(5);
        sClasses[i]->mUnknown61e = t.OneIn(2);
        sClasses[i]->mShootsHigh = t.OneIn(4);
        sClasses[i]->mField_3b0 = t.OneIn(2);
        sClasses[i]->mMinRange = t.OneIn(3) ? 2.0f : 0.0f;
        sUpgrades[i]->mField_219 = t.OneIn(4);
        sUpgrades[i]->mAttack = t.Random(0, 6) * 0.5f;
        sUpgrades[i]->mSpeed = t.Random(0, 3) * 0.5f;
        sUpgrades[i]->mRange = t.Random(0, 7) * 1.0f;
        sUpgrades[i]->mLineOfSight = t.Random(2, 7) * 1.0f;
        regions[thing->mTileX / 3 * 3 + thing->mTileY / 3].mUnits.push_back(thing);
        if (sClasses[i]->mField_194 > 1)
            regions[t.Random(0, kRegions - 1)].mUnits.push_back(thing);
    }
}

static void MakeArea(Test &t, U2DRectangle<S32> &area)
{
    if (t.OneIn(2)) {
        area.SetTopLeft(U2DPoint<S32>(-3, -3));                 // all of the map and more
        area.SetBottomRight(U2DPoint<S32>(12, 12));
    } else {
        area.SetTopLeft(U2DPoint<S32>(t.Random(-4, 4), t.Random(-4, 4)));
        area.SetBottomRight(U2DPoint<S32>(t.Random(2, 11), t.Random(2, 11)));
    }
}

static void PutSearch(Test &t, Class_0062ea64 &search)
{
    PutThing(t, search.mBest);
    t.Put(search.mPoints);
    t.Put(search.mIsFound);
    t.Put((U32)search.mLarge.size());
    for (U32 i = 0; i < search.mLarge.size(); i++)
        PutThing(t, search.mLarge[i]);
}

DIFFTEST(BestTarget, "FUN_0062e99d")
{
    EEUnit *(*find)(EEComplexUnit *, const U2DRectangle<S32> &, S32, S32, float);
    t.Function(find);
    MakeSearch(t);
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        U2DRectangle<S32> area;

        PlaceUnits(t, regions);
        MakeArea(t, area);
        bool isThere = !t.OneIn(3);
        PutThing(t, find(sThings[0], area, isThere ? sThings[0]->mTileX : t.Random(0, 8),
                         isThere ? sThings[0]->mTileY : t.Random(0, 8), t.Random(1, 3) * 0.5f));
    }
}

class Any {};                                                   // for a constructor

DIFFTEST(TargetSearchMade, "Class_0062ea64::Class_0062ea64")
{
    void *(Any::*make)(EEComplexUnit *, S32, S32, float);
    t.Function(make);
    MakeSearch(t);
    while (t.Case(2000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        union {
            double mAligned;
            char mBytes[sizeof(Class_0062ea64)];
        } room;
        Class_0062ea64 &search = *(Class_0062ea64 *)room.mBytes;

        PlaceUnits(t, regions);
        memset(&room, 0xcd, sizeof(room));
        (((Any *)room.mBytes)->*make)(sThings[t.Random(0, kThings - 1)], t.Random(-1, 9), t.Random(-1, 9),
                                      t.Random(1, 3) * 0.5f);
        PutThing(t, search.mUnit);
        PutThing(t, search.mBest);
        t.Put(search.mPlayer->mPlayerNumber);
        for (S32 i = 0; i < kThings; i++)
            t.Put(search.mUpgrade == (EEUnitClassUpgrade *)sUpgrades[i]);
        t.Put((U32)search.mLarge.size());
        t.Put(&search.mPlace, 8);
        t.Put(&search.mLineOfSight, 0x6f - 0x28);
    }
}

// Each kind of search by itself, for what it leaves of the best one
DIFFTEST(TargetsByRegion, "FUN_0063969a")
{
    S32 (*find)(const U2DPoint<S32> &, const U2DRectangle<S32> &, std::vector<EEComplexUnit *> &, Class_0062ea64 &);
    void *(Any::*make)(EEComplexUnit *, S32, S32, float);
    t.Function(find);
    t.Find("Class_0062ea64::Class_0062ea64", make);
    MakeSearch(t);
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        U2DRectangle<S32> area;
        std::vector<EEComplexUnit *> units;
        char room[sizeof(Class_0062ea64)];
        Class_0062ea64 &search = *(Class_0062ea64 *)room;

        PlaceUnits(t, regions);
        MakeArea(t, area);
        if (t.OneIn(8))
            units.push_back(sThings[0]);
        (((Any *)room)->*make)(sThings[0], sThings[0]->mTileX, sThings[0]->mTileY, 1.0f);
        t.Put(find(U2DPoint<S32>(sThings[0]->mTileX, sThings[0]->mTileY), area, units, search));
        t.Put((U32)units.size());
        PutSearch(t, search);
        search.mLarge.~vector();
    }
}

DIFFTEST(TargetsByDistance, "FUN_00639d7d")
{
    S32 (*find)(const GE2DPoint &, const U2DPoint<S32> &, const U2DRectangle<S32> &, std::vector<EEComplexUnit *> &,
                Class_0062ea64 &);
    void *(Any::*make)(EEComplexUnit *, S32, S32, float);
    t.Function(find);
    t.Find("Class_0062ea64::Class_0062ea64", make);
    MakeSearch(t);
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        U2DRectangle<S32> area;
        std::vector<EEComplexUnit *> units;
        char room[sizeof(Class_0062ea64)];
        Class_0062ea64 &search = *(Class_0062ea64 *)room;

        PlaceUnits(t, regions);
        MakeArea(t, area);
        if (t.OneIn(8))
            units.push_back(sThings[0]);
        if (t.OneIn(4))                                         // two on one place: only the first is kept
            const_cast<GETransformation &>(sThings[2]->GetLocation()) = sThings[1]->GetLocation();
        (((Any *)room)->*make)(sThings[0], sThings[0]->mTileX, sThings[0]->mTileY, 1.0f);
        t.Put(find(GE2DPoint(sThings[0]->GetX(), sThings[0]->GetY()), U2DPoint<S32>(sThings[0]->mTileX, sThings[0]->mTileY),
                   area, units, search));
        t.Put((U32)units.size());
        PutSearch(t, search);
        search.mLarge.~vector();
    }
}

static TechData_005bd8cf *sTechData[2];
static Made<EETechTreeNode> sTechNodes[2];

static EETechTreeNode *__fastcall Technology(EETechTree *, void *, S32 id)
{
    sTest->Put(id);
    return id == 0 ? NULL : (EETechTreeNode *)sTechNodes[id - 1];
}

static void __cdecl TakeTarget(EEComplexUnit *unit, EEUGAttackUnit *goal, EEComplexUnit *target)
{
    NoteUnits("take", unit, target);
    sTest->Put(goal == unit->mUnknown1ec);
}

static void MakeNewTargets(Test &t)
{
    MakeSearch(t);
    Replace(t, "EETechTree::FUN_004019a1", (void *)Technology);
    Replace(t, "FUN_0062cd12", (void *)TakeTarget);
    for (S32 i = 0; i < 2; i++) {
        sTechData[i] = new TechData_005bd8cf;
        sTechNodes[i]->mData = sTechData[i];
    }
}

static void PlaceTargets(Test &t, RTSRegion<EEComplexUnit *> *regions)
{
    PlaceUnits(t, regions);
    sTechData[0]->mKind = kTechWall;
    sTechData[1]->mKind = kTechUnitUpgrade;
    for (S32 i = 0; i < kThings; i++) {
        sClasses[i]->mTech = t.Random(0, 2);
        new (&sClasses[i]->mName) UString("target");            // for the log
        sPlayers[i / 2]->mTechTree = (EETechTree *)(EETechTreeNode *)sTechNodes[0];           // any will do
        sAttacks[i].Clear();
        *(void **)(EEUGAttackUnit *)sAttacks[i] = Original("EEUGAttackUnit::vftable");
        sAttacks[i]->mTargetUnit = sThings[t.Random(0, kThings - 1)];
        sThings[i]->mUnknown1ec = sAttacks[i];
        ((U32 *)(EEComplexUnit *)sThings[i])[0xb0 / 4] = t.OneIn(2) ? 3 : 0;
    }
}

DIFFTEST(NewTarget, "FUN_00630013")
{
    bool (*find)(EEFOFindNewTargetScreenBase &, EEUnitGoal *, EEComplexUnit *, const U2DPoint<S32> &, S32, bool, bool);
    t.Function(find);
    MakeNewTargets(t);
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        void *screen[3];

        PlaceTargets(t, regions);
        screen[0] = Original("EEFOFindNewTargetNearOldTarget::vftable");
        screen[1] = (EEComplexUnit *)sThings[t.Random(1, kThings - 1)];
        *(float *)&screen[2] = t.OneIn(2) ? 200.0f : 25.0f;
        t.Put(find(*(EEFOFindNewTargetScreenBase *)screen, (EEUGAttackUnit *)sAttacks[0], sThings[0], U2DPoint<S32>(t.Random(0, 8), t.Random(0, 8)),
                   t.Random(1, 5), t.OneIn(2), t.OneIn(2)));
    }
}

// Targets by themselves, walls of three to five parts and gates
DIFFTEST(TargetGivenUp, "FUN_0062cd76")
{
    void (*giveUp)(EEComplexUnit *, EEComplexUnit *);
    static Virtuals gateTable;
    t.Function(giveUp);
    MakeNewTargets(t);
    gateTable.Copy("EEUCGate::vftable", 80);
    gateTable.Set(22, (void *)IsPassable);
    gateTable.Set(26, (void *)CanBeHurt);
    while (t.Case(10000)) {
        RTSRegion<EEComplexUnit *> regions[kRegions];
        S32 count = t.OneIn(3) ? 0 : t.Random(3, 5);
        S32 target = t.Random(1, 5);

        PlaceTargets(t, regions);
        for (S32 i = 0; i < count; i++) {
            EEComplexUnit *part = sThings[(target + i) % 5 + 1];
            part->mUnknown1cc = i == 0 ? NULL : (EEComplexUnit *)sThings[(target + i - 1) % 5 + 1];
            part->mUnknown1d0 = i == count - 1 ? NULL : (EEComplexUnit *)sThings[(target + i + 1) % 5 + 1];
        }
        EEComplexUnit *unit = sThings[count == 0 ? target : (target + t.Random(0, count - 1)) % 5 + 1];
        if (t.OneIn(2)) {
            unit->mClass->mClassType = kClassGate;
            gateTable.Give(unit->mClass);
        }
        giveUp(sThings[0], unit);
    }
}
